package com.dishii.soh;

import java.io.ByteArrayOutputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;

/**
 * Turns the native crash trace that Android keeps for the previous process (ApplicationExitInfo,
 * a "tombstone" protobuf) into a short readable report: signal, fault address and the stack of the
 * thread that crashed. It is a tiny hand-written protobuf reader, so it needs no library and no
 * Android classes. Every read is bounds-checked: a truncated or unexpected trace yields a shorter
 * report instead of an exception.
 *
 * Field numbers follow AOSP system/core/debuggerd/proto/tombstone.proto:
 * Tombstone { pid=5, tid=6, signal_info=10, abort_message=14, threads(map)=16 },
 * Signal { number=1, name=2, code=3, code_name=4, fault_address=9 },
 * Thread { id=1, name=2, current_backtrace=4 },
 * BacktraceFrame { rel_pc=1, pc=2, function_name=4, function_offset=5, file_name=6 }.
 */
final class NativeCrashReport {
    private static final int MAX_FRAMES = 40;
    private static final int MAX_THREADS_LISTED = 40;
    private static final int MAX_STALL_THREADS = 14;
    private static final int STALL_FRAMES = 18;

    private NativeCrashReport() {}

    private static final class Reader {
        final byte[] data;
        int pos;
        final int end;

        Reader(byte[] data, int start, int end) {
            this.data = data;
            this.pos = start;
            this.end = Math.min(end, data.length);
        }

        boolean more() {
            return pos < end;
        }

        long varint() {
            long result = 0;
            int shift = 0;
            while (pos < end && shift < 64) {
                int b = data[pos++] & 0xff;
                result |= (long) (b & 0x7f) << shift;
                if ((b & 0x80) == 0) {
                    return result;
                }
                shift += 7;
            }
            pos = end; // truncated: stop reading
            return 0;
        }
    }

    /** One decoded field: either a number (wire type 0/1/5) or a byte range (wire type 2). */
    private static final class Field {
        int number;
        int wire;
        long value;
        int start;
        int length;
    }

    private static Field next(Reader r) {
        if (!r.more()) {
            return null;
        }
        long key = r.varint();
        Field f = new Field();
        f.number = (int) (key >>> 3);
        f.wire = (int) (key & 7);
        switch (f.wire) {
            case 0:
                f.value = r.varint();
                return f;
            case 1:
                if (r.pos + 8 > r.end) {
                    r.pos = r.end;
                    return null;
                }
                long v = 0;
                for (int i = 7; i >= 0; i--) {
                    v = (v << 8) | (r.data[r.pos + i] & 0xff);
                }
                r.pos += 8;
                f.value = v;
                return f;
            case 5:
                if (r.pos + 4 > r.end) {
                    r.pos = r.end;
                    return null;
                }
                long w = 0;
                for (int i = 3; i >= 0; i--) {
                    w = (w << 8) | (r.data[r.pos + i] & 0xff);
                }
                r.pos += 4;
                f.value = w & 0xffffffffL;
                return f;
            case 2:
                long len = r.varint();
                if (len < 0 || r.pos + len > r.end) {
                    // The trace is cut off inside this field: expose what is there and stop.
                    f.start = r.pos;
                    f.length = r.end - r.pos;
                    r.pos = r.end;
                    return f;
                }
                f.start = r.pos;
                f.length = (int) len;
                r.pos += (int) len;
                return f;
            default:
                r.pos = r.end; // unknown wire type: cannot continue safely
                return null;
        }
    }

    private static String text(byte[] d, Field f) {
        return new String(d, f.start, f.length, StandardCharsets.UTF_8).replace("\0", "").trim();
    }

    private static String shortFile(String path) {
        int slash = path.lastIndexOf('/');
        return slash >= 0 ? path.substring(slash + 1) : path;
    }


    private static boolean isSystemHelperThread(String name) {
        return name.startsWith("binder:") || name.startsWith("hwui") || name.startsWith("Finalizer")
                || name.startsWith("Reference") || name.startsWith("HeapTask") || name.startsWith("Jit thread")
                || name.startsWith("Profile Saver") || name.startsWith("Signal Catcher")
                || name.startsWith("perfetto") || name.startsWith("Tracing") || name.startsWith("queued-work")
                || name.startsWith("Interaction") || name.startsWith("SurfaceSync") || name.startsWith("Insets")
                || name.startsWith("AudioPort") || name.startsWith("Metrics") || name.startsWith("RenderThread")
                || name.startsWith("AudioTrack");
    }

    private static void appendFrames(StringBuilder out, byte[] d, List<Field> frames, int max) {
        int shown = 0;
        for (Field fr : frames) {
            if (shown++ >= max) {
                out.append("    ...\n");
                break;
            }
            long relPc = 0;
            String fn = "", file = "";
            long fnOff = 0;
            Reader fr2 = new Reader(d, fr.start, fr.start + fr.length);
            Field x;
            while ((x = next(fr2)) != null) {
                if (x.number == 1 && x.wire == 0) {
                    relPc = x.value;
                } else if (x.number == 4 && x.wire == 2) {
                    fn = text(d, x);
                } else if (x.number == 5 && x.wire == 0) {
                    fnOff = x.value;
                } else if (x.number == 6 && x.wire == 2) {
                    file = text(d, x);
                }
            }
            out.append("    #").append(shown - 1).append(" ").append(shortFile(file))
                    .append(" +0x").append(Long.toHexString(relPc)).append(" ")
                    .append(fn.isEmpty() ? "(no symbol)" : fn);
            if (!fn.isEmpty() && fnOff != 0) {
                out.append("+").append(fnOff);
            }
            out.append("\n");
        }
    }

    /** Readable report for one native crash trace. Never throws. */
    static String decode(byte[] d) {
        StringBuilder out = new StringBuilder();
        try {
            long pid = 0;
            long crashTid = -1;
            String signal = "";
            String abortMessage = "";
            Field signalField = null;
            List<Field> threads = new ArrayList<>();

            Reader top = new Reader(d, 0, d.length);
            Field f;
            while ((f = next(top)) != null) {
                if (f.number == 5 && f.wire == 0) {
                    pid = f.value;
                } else if (f.number == 6 && f.wire == 0) {
                    crashTid = f.value;
                } else if (f.number == 10 && f.wire == 2) {
                    signalField = f;
                } else if (f.number == 14 && f.wire == 2) {
                    abortMessage = text(d, f);
                } else if (f.number == 16 && f.wire == 2) {
                    threads.add(f);
                }
            }

            if (signalField != null) {
                String name = "", codeName = "";
                long code = 0, fault = 0;
                boolean hasFault = false;
                Reader sr = new Reader(d, signalField.start, signalField.start + signalField.length);
                Field s;
                while ((s = next(sr)) != null) {
                    if (s.number == 2 && s.wire == 2) {
                        name = text(d, s);
                    } else if (s.number == 3 && s.wire == 0) {
                        code = s.value;
                    } else if (s.number == 4 && s.wire == 2) {
                        codeName = text(d, s);
                    } else if (s.number == 9 && s.wire == 0) {
                        fault = s.value;
                        hasFault = true;
                    }
                }
                signal = name + " " + codeName + " (code " + code + ")"
                        + (hasFault ? " fault address 0x" + Long.toHexString(fault) : "");
            }
            out.append("  pid ").append(pid).append(" crash tid ").append(crashTid).append("\n");
            out.append("  signal: ").append(signal.isEmpty() ? "(not in trace)" : signal).append("\n");
            if (!abortMessage.isEmpty()) {
                out.append("  abort message: ").append(abortMessage).append("\n");
            }

            final boolean stall = abortMessage.contains("stall watchdog");
            int stallThreadsShown = 0;
            boolean crashThreadFound = false;
            StringBuilder others = new StringBuilder();
            int othersListed = 0;
            for (Field entry : threads) {
                // map<uint32, Thread> entry: key=1, value=2 (the Thread message)
                Reader er = new Reader(d, entry.start, entry.start + entry.length);
                long tid = -1;
                Field value = null;
                Field e;
                while ((e = next(er)) != null) {
                    if (e.number == 1 && e.wire == 0) {
                        tid = e.value;
                    } else if (e.number == 2 && e.wire == 2) {
                        value = e;
                    }
                }
                if (value == null) {
                    continue;
                }
                String threadName = "";
                List<Field> frames = new ArrayList<>();
                Reader tr = new Reader(d, value.start, value.start + value.length);
                Field t;
                while ((t = next(tr)) != null) {
                    if (t.number == 1 && t.wire == 0) {
                        tid = t.value;
                    } else if (t.number == 2 && t.wire == 2) {
                        threadName = text(d, t);
                    } else if (t.number == 4 && t.wire == 2) {
                        frames.add(t);
                    }
                }
                if (tid == crashTid) {
                    crashThreadFound = true;
                    out.append("  CRASHED THREAD ").append(tid).append(" \"").append(threadName).append("\":\n");
                    appendFrames(out, d, frames, MAX_FRAMES);
                } else {
                    if (othersListed < MAX_THREADS_LISTED) {
                        others.append(others.length() == 0 ? "" : ", ").append(threadName);
                        othersListed++;
                    }
                    if (stall && !frames.isEmpty() && !isSystemHelperThread(threadName)
                            && stallThreadsShown < MAX_STALL_THREADS) {
                        stallThreadsShown++;
                        out.append("  THREAD ").append(tid).append(" \"").append(threadName).append("\":\n");
                        appendFrames(out, d, frames, STALL_FRAMES);
                    }
                }
            }
            if (!crashThreadFound) {
                out.append("  crashed thread not present in the (possibly truncated) trace\n");
            }
            if (others.length() > 0) {
                out.append("  other threads: ").append(others).append("\n");
            }
        } catch (Throwable t) {
            out.append("  (trace could not be decoded: ").append(t).append(")\n");
        }
        return out.toString();
    }

    /** Test helper: decode a trace file from the command line. */
    public static void main(String[] args) throws Exception {
        ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        try (java.io.InputStream in = new java.io.FileInputStream(args[0])) {
            byte[] buffer = new byte[8192];
            int length;
            while ((length = in.read(buffer)) > 0) {
                bytes.write(buffer, 0, length);
            }
        }
        System.out.print(decode(bytes.toByteArray()));
    }
}
