#include <algorithm>
#include <deque>
#include <string>
#include <vector>
#include <ship/Context.h>
#include <libultraship/bridge/consolevariablebridge.h>
#include "soh/cvar_prefixes.h"
#include <ship/resource/ResourceManager.h>

#include "soh/resource/type/Text.h"

extern "C" {
#include <message_data_static.h>
}

extern "C" MessageTableEntry* sNesMessageEntryTablePtr;
extern "C" MessageTableEntry* sGerMessageEntryTablePtr;
extern "C" MessageTableEntry* sFraMessageEntryTablePtr;
extern "C" MessageTableEntry* sJpnMessageEntryTablePtr;
extern "C" MessageTableEntry* sStaffMessageEntryTablePtr;
extern "C" MessageTableEntry* sIndMessageEntryTablePtr;
// extern "C" MessageTableEntry* _message_0xFFFC_nes;

static void SetMessageEntry(MessageTableEntry& entry, const SOH::MessageEntry& msgEntry) {
    entry.textId = msgEntry.id;
    entry.typePos = (msgEntry.textboxType << 4) | msgEntry.textboxYPos;
    entry.segment = msgEntry.msg.c_str();
    entry.msgSize = static_cast<u32>(msgEntry.msg.size());
}

static void OTRMessage_LoadCustom(const std::string& folderPath, MessageTableEntry*& table, size_t tableSize) {
    auto lst = *Ship::Context::GetRawInstance()->GetResourceManager()->GetArchiveManager()->ListFiles(folderPath).get();

    for (auto& tPath : lst) {
        auto file = std::static_pointer_cast<SOH::Text>(
            Ship::Context::GetRawInstance()->GetResourceManager()->LoadResource(tPath));

        for (size_t j = 0; j < file->messages.size(); ++j) {
            // Check if same text ID exists already
            auto existingEntry = std::find_if(table, table + tableSize, [id = file->messages[j].id](const auto& entry) {
                return entry.textId == id;
            });

            if (existingEntry != table + tableSize) {
                // Replace existing message
                SetMessageEntry(*existingEntry, file->messages[j]);
            }
        }
    }
}


// ---------------------------------------------------------------------------------------------------------------
// Indonesian text reflow
//
// The Indonesian translation was written with line breaks that fit a wider text box than the one the PC/Android
// renderer draws, so many lines run past the right edge. When the Indonesian table is loaded each overflowing line
// is wrapped at a space, the remainder is pushed onto the following line, and anything that no longer fits in the
// box is moved into a new box. Text that already fits is left byte-for-byte as the translator wrote it.
// ---------------------------------------------------------------------------------------------------------------
extern "C" float sFontWidths[144];

namespace {
struct ReflowTok {
    std::string bytes;
    float w = 0;
    bool space = false;
};
using ReflowLine = std::vector<ReflowTok>;

int ReflowArgLen(uint8_t c) {
    switch (c) {
        case 0x05: case 0x06: case 0x0C: case 0x0E: case 0x13: case 0x14: case 0x1E:
            return 1;
        case 0x07: case 0x11: case 0x12:
            return 2;
        case 0x15:
            return 3;
        default:
            return 0;
    }
}

bool ReflowIsTerminator(uint8_t c) {
    return c == 0x02 || c == 0x04 || c == 0x07 || c == 0x0A || c == 0x0B || c == 0x0C;
}

// Codes whose on-screen layout we can't predict; a box containing one is never touched.
bool ReflowIsUnsafe(uint8_t c) {
    return c == 0x06 || c == 0x10 || c == 0x15 || c == 0x1B || c == 0x1C || c == 0x1D || c == 0x1E;
}

float ReflowLineWidth(const ReflowLine& l) {
    float w = 0;
    for (auto& t : l)
        w += t.w;
    return w;
}

std::string ReflowSegment(const std::vector<ReflowLine>& in, float limit, int cap) {
    std::vector<ReflowLine> lines = in;
    bool changed = false;

    for (size_t i = 0; i < lines.size(); i++) {
        while (ReflowLineWidth(lines[i]) > limit) {
            // last space that keeps the head inside the limit; if none fits, break at the first space
            int best = -1;
            float w = 0;
            for (size_t k = 0; k < lines[i].size(); k++) {
                if (lines[i][k].space && w <= limit) {
                    best = (int)k;
                }
                w += lines[i][k].w;
                if (w > limit && best >= 0) {
                    break;
                }
            }
            if (best < 0) {
                for (size_t k = 1; k + 1 < lines[i].size(); k++) {
                    if (lines[i][k].space) {
                        best = (int)k;
                        break;
                    }
                }
            }
            if (best <= 0) {
                break; // a single over-long word; nothing sensible to do
            }
            ReflowLine tail(lines[i].begin() + best + 1, lines[i].end());
            lines[i].erase(lines[i].begin() + best, lines[i].end());
            // drop trailing spaces on the head
            while (!lines[i].empty() && lines[i].back().space)
                lines[i].pop_back();
            changed = true;

            if (i + 1 < lines.size() && !lines[i + 1].empty()) {
                ReflowTok sp;
                sp.bytes = " ";
                sp.w = sFontWidths[0];
                sp.space = true;
                tail.push_back(sp);
                tail.insert(tail.end(), lines[i + 1].begin(), lines[i + 1].end());
                lines[i + 1] = tail;
            } else {
                lines.insert(lines.begin() + i + 1, tail);
            }
            if (tail.empty()) {
                break;
            }
            break; // continue the loop on the next line
        }
    }

    if (!changed) {
        return {};
    }

    std::string out;
    char color = '@';
    for (size_t i = 0; i < lines.size(); i++) {
        if (i > 0) {
            if ((int)i >= cap && ((int)i % cap) == 0) {
                out += '\x04';
                if (color != '@') {
                    out += '\x05';
                    out += color;
                }
            } else {
                out += '\x01';
            }
        }
        for (size_t k = 0; k < lines[i].size(); k++) {
            const auto& t = lines[i][k];
            if (t.bytes.size() == 2 && t.bytes[0] == '\x05') {
                color = t.bytes[1];
            }
            out += t.bytes;
        }
    }
    return out;
}

std::string ReflowMessage(const std::string& msg, float limit) {
    // Split into box segments. Each segment keeps its terminator (and the terminator's arguments).
    std::string out;
    size_t pos = 0;
    bool any = false;

    while (pos < msg.size()) {
        std::vector<ReflowLine> lines(1);
        std::string trailer;
        std::string raw;
        bool unsafe = false;
        int origLines = 1;
        std::string carriedColorFix;

        while (pos < msg.size()) {
            uint8_t c = (uint8_t)msg[pos];
            if (c >= 0x20) {
                pos++; // printable character: consume it (forgetting this looped forever)
            }
            if (c < 0x20) {
                int n = ReflowArgLen(c);
                std::string code = msg.substr(pos, 1 + n);
                pos += 1 + n;
                if (ReflowIsTerminator(c)) {
                    trailer = code;
                    raw += code;
                    break;
                }
                raw += code;
                if (c == 0x01) {
                    lines.emplace_back();
                    origLines++;
                    continue;
                }
                if (ReflowIsUnsafe(c)) {
                    unsafe = true;
                }
                ReflowTok t;
                t.bytes = code;
                if (c == 0x0F) {
                    t.w = 48; // player name
                } else if (c >= 0x16 && c <= 0x19) {
                    t.w = 60; // timers / scores
                } else if (c == 0x1F) {
                    t.w = 60;
                }
                lines.back().push_back(t);
            } else {
                ReflowTok t;
                t.bytes = std::string(1, (char)c);
                t.space = (c == ' ');
                t.w = (c - ' ' < 144) ? sFontWidths[c - ' '] : 8.0f;
                // "dalam semalam.Pastikan": a lost box break leaves sentence ends glued to the next word
                if (!lines.back().empty() && c >= 'A' && c <= 'Z') {
                    const auto& prev = lines.back().back();
                    if (prev.bytes.size() == 1 && (prev.bytes[0] == '.' || prev.bytes[0] == '!' || prev.bytes[0] == '?') &&
                        lines.back().size() >= 2) {
                        const auto& before = lines.back()[lines.back().size() - 2];
                        if (before.bytes.size() == 1 && before.bytes[0] >= 'a' && before.bytes[0] <= 'z') {
                            ReflowTok sp;
                            sp.bytes = " ";
                            sp.w = sFontWidths[0];
                            sp.space = true;
                            lines.back().push_back(sp);
                            raw += ' ';
                        }
                    }
                }
                lines.back().push_back(t);
                raw += (char)c;
            }
        }

        bool tooWide = false;
        for (auto& l : lines) {
            if (ReflowLineWidth(l) > limit) {
                tooWide = true;
            }
        }

        std::string body;
        if (!unsafe && tooWide) {
            int cap = std::max(3, origLines);
            body = ReflowSegment(lines, limit, cap);
        }
        if (!body.empty()) {
            out += body;
            out += trailer;
            any = true;
        } else {
            out += raw;
        }
    }
    return any ? out : msg;
}
} // namespace

static std::deque<std::string> sReflowedMessages;

MessageTableEntry* OTRMessage_LoadTable(const std::string& filePath, bool isNES, bool reflow = false) {
    auto file = std::static_pointer_cast<SOH::Text>(
        Ship::Context::GetRawInstance()->GetResourceManager()->LoadResource(filePath));

    if (file == nullptr)
        return nullptr;

    // Allocate room for an additional message
    // OTRTODO: Should not be malloc'ing here. It's fine for now since we check elsewhere that the message table is
    // already null.
    // The Indonesian table has no 0xFFFF terminator of its own, and Message_FindMessage walks until it sees one, so
    // reserve room for it (zeroed so the lookup loop can never run off the end).
    const size_t extra = reflow ? 1 : 0;
    MessageTableEntry* table =
        (MessageTableEntry*)calloc(file->messages.size() + extra, sizeof(MessageTableEntry));
    if (reflow) {
        static const char kEmpty[] = "\x02";
        table[file->messages.size()].textId = 0xFFFF;
        table[file->messages.size()].segment = kEmpty;
        table[file->messages.size()].msgSize = 1;
    }

    for (size_t i = 0; i < file->messages.size(); i++) {
        SetMessageEntry(table[i], file->messages[i]);

        if (reflow && file->messages[i].id != 0xFFFF) {
            const float limit = (float)CVarGetInteger(CVAR_SETTING("IndonesianWrapWidth"), 285);
            std::string fixed = ReflowMessage(file->messages[i].msg, limit);
            if (fixed != file->messages[i].msg) {
                sReflowedMessages.push_back(std::move(fixed));
                table[i].segment = sReflowedMessages.back().c_str();
                table[i].msgSize = static_cast<u32>(sReflowedMessages.back().size());
            }
        }

        if (isNES && file->messages[i].id == 0xFFFC)
            _message_0xFFFC_nes = (char*)file->messages[i].msg.c_str();
    }
    OTRMessage_LoadCustom("override/" + filePath.substr(0, filePath.find_last_of('/')) + "/*", table,
                          file->messages.size() + 1);

    // Assert that the first message starts at the first text ID
    assert(table[0].textId == 0x0001);

    return table;
}

// Loaded on demand the first time Indonesian is selected, so the default (English) startup path never touches it.
extern "C" void OTRMessage_LoadIndonesian() {
    static bool tried = false;
    if (tried || sIndMessageEntryTablePtr != NULL) {
        return;
    }
    tried = true;
    try {
        sIndMessageEntryTablePtr =
            OTRMessage_LoadTable("text/ind_message_data_static/ind_message_data_static", false, true);
    } catch (...) {
        sIndMessageEntryTablePtr = NULL;
    }
}

extern "C" void OTRMessage_Init() {
    // OTRTODO: Added a lot of null checks here so that we don't malloc the table multiple times causing a memory leak.
    // We really ought to fix the implementation such that we aren't malloc'ing new tables.
    // Once we fix the implementation, remove these NULL checks.
    if (sNesMessageEntryTablePtr == NULL) {
        sNesMessageEntryTablePtr = OTRMessage_LoadTable("text/nes_message_data_static/nes_message_data_static", true);
    }
    if (sGerMessageEntryTablePtr == NULL) {
        sGerMessageEntryTablePtr = OTRMessage_LoadTable("text/ger_message_data_static/ger_message_data_static", false);
    }
    if (sFraMessageEntryTablePtr == NULL) {
        sFraMessageEntryTablePtr = OTRMessage_LoadTable("text/fra_message_data_static/fra_message_data_static", false);
    }
    if (sJpnMessageEntryTablePtr == NULL) {
        sJpnMessageEntryTablePtr = OTRMessage_LoadTable("text/jpn_message_data_static/jpn_message_data_static", false);
    }
    // Note: Make sure this loads after PAL nes_message_data_static, so that message 0xFFFC is definitely loaded if it
    // exists
    if (sNesMessageEntryTablePtr == NULL) {
        sNesMessageEntryTablePtr =
            OTRMessage_LoadTable("text/nes_message_data_static/ntsc_nes_message_data_static", false);
    }

    if (sStaffMessageEntryTablePtr == NULL) {
        auto file2 =
            std::static_pointer_cast<SOH::Text>(Ship::Context::GetRawInstance()->GetResourceManager()->LoadResource(
                "text/staff_message_data_static/staff_message_data_static"));
        // OTRTODO: Should not be malloc'ing here. It's fine for now since we check that the message table is already
        // null.
        sStaffMessageEntryTablePtr = (MessageTableEntry*)malloc(sizeof(MessageTableEntry) * file2->messages.size());

        for (size_t i = 0; i < file2->messages.size(); i++) {
            SetMessageEntry(sStaffMessageEntryTablePtr[i], file2->messages[i]);
        }
        OTRMessage_LoadCustom("override/text/staff_message_data_static/*", sStaffMessageEntryTablePtr,
                              file2->messages.size());

        // Assert staff credits start at the first credits ID
        assert(sStaffMessageEntryTablePtr[0].textId == 0x0500);
    }
}
