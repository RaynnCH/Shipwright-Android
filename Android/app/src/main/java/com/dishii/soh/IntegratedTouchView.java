package com.dishii.soh;

import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.ColorMatrix;
import android.graphics.ColorMatrixColorFilter;
import android.graphics.Paint;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.graphics.drawable.Drawable;
import android.util.SparseArray;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowInsets;
import java.util.ArrayList;

/** SOH adapter for Ocarina ReTuned's normalized layout/editor and pointer ownership. */
final class IntegratedTouchView extends View {
    private final MainActivity host;
    private final SharedPreferences preferences;
    private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
    private Typeface iconTypeface;
    private final Drawable modernCross, modernCrossItems;
    private final RectF modernDpad = new RectF();
    private float lastDpadOpacity = -1;
    private ColorMatrixColorFilter dpadOpacityFilter;
    private final ArrayList<Control> controls = new ArrayList<>();
    private final SparseArray<Control> fingers = new SparseArray<>();
    private boolean swipeLook = true, swipeInvertY;
    private float swipeSens = 1f;
    private int swipePointer = -1;
    private float swipeLastX, swipeLastY, swipePendX, swipePendY;
    private final Runnable swipeTick = new Runnable() {
        @Override public void run() {
            if (swipePointer < 0) return;
            float range = 24f * getResources().getDisplayMetrics().density;
            float sx = Math.max(-1f, Math.min(1f, swipePendX / range * swipeSens));
            float sy = Math.max(-1f, Math.min(1f, swipePendY / range * swipeSens));
            swipePendX = 0; swipePendY = 0;
            host.integratedLook(sx, swipeInvertY ? -sy : sy, true);
            postOnAnimation(this);
        }
    };
    private void endSwipe() {
        if (swipePointer < 0) return;
        swipePointer = -1; removeCallbacks(swipeTick);
        host.integratedLook(0, 0, false);
    }
    private final RectF[] editorButtons = {new RectF(), new RectF(), new RectF(), new RectF(), new RectF(), new RectF(), new RectF()};
    private final float[] anchors = new float[30]; // B, three C items, four D-pad items, Navi/C-up, A action
    private TouchLayout placement = new TouchLayout(), saved;
    private int mode, dragPointer = -1, state;
    // Native-touch menu chrome state bits: pause touch, journal, save prompt.
    private static final int MENU_CHROME_MASK = (1 << 19) | (1 << 20) | (1 << 21);
    // Glass pause draws its own Back/OK bar, so the touch chrome pills stay off.
    private static final int MENU_GLASS_BIT = 1 << 22;
    private final RectF chromeBack = new RectF(), chromeOk = new RectF();
    private int chromePointer = -1, chromeAction; // owner finger; action 1=Back, 2=OK, 0=forwarded pointer
    private boolean chromeForwarded;
    private float chromeLastX, chromeLastY;
    private int[] bindings;
    private boolean enabled, shown = true, editing, floatingLeft = true, floatingRight = true, suspended, transparentSticks;
    private float scale = 1, opacity = .55f, unit = 1, left, top, right, bottom;
    private String selected = "";
    private float dragX, dragY;
    private Control dragged;
    private int resizeCorner = -1;
    private float resizeStartX, resizeStartY, resizeWidth, resizeHeight, resizeScale, fixedX, fixedY;
    private TouchLayout gestureStart;

    private static final class Control {
        final String key, label;
        final int mask, slot, color, stick;
        int action = -1; // bound game action (TouchBindings), -1 = fixed control
        final RectF bounds;
        int pointer = -1;
        float cx, cy, dx, dy;
        Control(String key, String label, int mask, int slot, int color, int stick, RectF bounds) {
            this.key = key; this.label = label; this.mask = mask; this.slot = slot; this.color = color;
            this.stick = stick; this.bounds = bounds; cx = bounds.centerX(); cy = bounds.centerY();
        }
    }

    IntegratedTouchView(MainActivity host) {
        super(host); this.host = host;
        preferences = host.getSharedPreferences("soh-integrated-touch-layouts", Context.MODE_PRIVATE);
        modernCross = host.getDrawable(R.drawable.modern_touch_cross).mutate();
        modernCrossItems = host.getDrawable(R.drawable.modern_touch_cross_items).mutate();
        try {
            paint.setTypeface(Typeface.createFromAsset(host.getAssets(), "fonts/FiraSansCondensed-Bold.ttf"));
        } catch (RuntimeException missingFont) {
            paint.setTypeface(Typeface.create("sans-serif-condensed", Typeface.BOLD));
        }
        try {
            iconTypeface = Typeface.createFromAsset(host.getAssets(), "fonts/MaterialSymbolsRounded-Regular.ttf");
        } catch (RuntimeException missingFont) { iconTypeface = null; }
        setFocusable(false); setClickable(true); setContentDescription("Integrated touch controller");
        setVisibility(GONE);
    }

    void configure(int nextMode, boolean enabled, boolean floatingLeft, boolean floatingRight, float scale, float opacity, boolean transparentSticks,
                   boolean swipeLook, float swipeSens, boolean swipeInvertY) {
        if (mode != nextMode) {
            cancelInputs(); editing = false; mode = nextMode;
            placement = TouchLayout.decode(preferences.getString("preset" + mode, ""));
            shown = true;
        }
        boolean nextEnabled = enabled && nextMode > 0;
        if (nextEnabled != this.enabled && mode == nextMode) cancelInputs();
        this.enabled = nextEnabled;
        bindings = host.integratedTouchBindings(mode);
        this.floatingLeft = floatingLeft;
        this.floatingRight = floatingRight;
        this.transparentSticks = transparentSticks;
        this.swipeLook = swipeLook;
        this.swipeSens = Math.max(.25f, Math.min(3f, swipeSens));
        this.swipeInvertY = swipeInvertY;
        this.scale = Math.max(.75f, Math.min(1.5f, scale));
        this.opacity = Math.max(.15f, Math.min(1, opacity));
        setVisibility(this.enabled ? VISIBLE : GONE);
        // No cancelInputs() here: configure() also runs on unrelated settings callbacks, and
        // cancelling wipes queued menu taps. Mode/enabled changes above already cancelled.
        layoutControls(); invalidate();
    }

    void resume() { suspended = false; invalidate(); }
    void suspend() { suspended = true; if (editing) finishEditing(false); cancelInputs(); host.integratedTouchReset(); }
    boolean cancelEditing() { if (!editing) return false; finishEditing(false); return true; }
    void startEditing() {
        if (!enabled || editing) return;
        cancelInputs(); saved = placement.copy(); editing = true; selected = "";
        layoutControls(); invalidate();
        announceForAccessibility("Drag controls to move them. Add brings back a removed control, Remove hides the selected one, minus and plus resize it, corner handles also resize. Save, Reset and Cancel are at the top.");
    }
    private void finishEditing(boolean save) {
        if (save) preferences.edit().putString("preset" + mode, placement.encode()).apply();
        else placement = saved;
        editing = false; dragged = null; dragPointer = -1; resizeCorner = -1; gestureStart = null;
        cancelInputs(); layoutControls(); invalidate();
    }

    private void add(String key, String label, int mask, int slot, int color,
                     float x, float y, float width, float height, int stick) {
        int bindingIndex = TouchBindings.index(key);
        int boundAction = -1;
        if (bindingIndex >= 0 && bindings != null && bindings.length == TouchBindings.KEYS.length) {
            int action = bindings[bindingIndex];
            boundAction = action;
            if (action == 0 && !editing) return;
            if (key.equals("fairy") && action != TouchBindings.NAVI && mode != 4) label = "Item";
            mask = TouchBindings.mask(action, (state & 4) != 0, (state & 64) != 0);
            slot = TouchBindings.slot(action, (state & 4) != 0);
        }
        float[] p = modern() && isDpadDirection(key) ? null : placement.get(key);
        float s = p == null ? 1 : p[2];
        boolean sharedFooter = modern() && (key.equals("settings") || key.equals("start") ||
                key.equals("map") || key.equals("cu"));
        // Modern's other controls use ReTuned's 16-unit margin. This shared row
        // uses GameCube's 12-unit margin too, including at larger UI scales.
        float adjustment = sharedFooter ? 4*unit : 0;
        float insetLeft=left-adjustment,insetRight=right-adjustment,insetTop=top-adjustment,insetBottom=bottom-adjustment;
        float w = Math.min(width * unit * s, getWidth() - insetLeft - insetRight);
        float h = Math.min(height * unit * s, getHeight() - insetTop - insetBottom);
        float cx = p == null ? x * getWidth() : p[0] * getWidth();
        float cy = p == null ? y * getHeight() : p[1] * getHeight();
        cx = Math.max(insetLeft + w/2, Math.min(getWidth() - insetRight - w/2, cx));
        cy = Math.max(insetTop + h/2, Math.min(getHeight() - insetBottom - h/2, cy));
        Control control = new Control(key, label, mask, slot, color, stick, new RectF(cx-w/2,cy-h/2,cx+w/2,cy+h/2));
        control.action = boundAction;
        controls.add(control);
    }
    private void face(String key, String label, int mask, int slot, int color, float x, float y, float size) {
        add(key, label, mask, slot, color, x, y, size, size, -1);
    }
    private void dockedFace(String key, String label, int mask, int slot, int color,
                            float rightOffset, float bottomOffset, float size) {
        // Dusklight's GameCube cluster uses fixed edge offsets instead of stretching
        // the button spacing with the display's aspect ratio. Saved centers still win.
        face(key,label,mask,slot,color,
                (getWidth()-(rightOffset+size/2)*unit)/getWidth(),
                (getHeight()-(bottomOffset+size/2)*unit)/getHeight(),size);
    }

    private int ringPointer = -1;     // finger dragging on the item strip
    private float stripStartX;         // where that drag started
    private int stripBase;             // item that was selected when the drag started (or was tapped)
    private int stripCount;
    /** The item strip (OoT Remake style) is centred at (W/2, .47H); slots are .213H apart and .134H wide. Keep in
     *  sync with RemakeControlsOverlay. Returns the strip offset (-3..3) of the slot under (x,y), or MIN_VALUE. */
    private int stripOffsetAt(float x, float y) {
        float h = getHeight(), spacing = h*.213f, half = h*.134f*.6f;
        if (Math.abs(y - h*.47f) > half) return Integer.MIN_VALUE;
        int k = Math.round((x - getWidth()*.5f) / spacing);
        if (k < -3 || k > 3 || Math.abs(x - (getWidth()*.5f + k*spacing)) > half) return Integer.MIN_VALUE;
        return k;
    }
    private void stripSelect(int index) {
        if (stripCount <= 0) return;
        host.integratedRingSelect(((index % stripCount) + stripCount) % stripCount);
    }
    private boolean stripMoved;       // the drag moved far enough to count as a slide, not a tap
    private int stripTapOffset;        // slot that was pressed; picked on release if the finger did not slide
    private boolean stripRing;        // true while the drag is on the ring (not the slide strip)
    /** Item index under (x,y) on the quick-select ring (centre = screen centre, radius .30*H), or -1. Keep in sync
     *  with the ring drawn by RemakeControlsOverlay. */
    private int ringIndexAt(float x, float y, int count) {
        float dx = x - getWidth()*.5f, dy = y - getHeight()*.5f, radius = getHeight()*.30f;
        float dist = (float)Math.hypot(dx, dy);
        if (count <= 0 || dist < radius*.30f || dist > radius*1.7f) return -1;
        double angle = Math.atan2(dy, dx) + Math.PI/2; // 0 = straight up, clockwise
        if (angle < 0) angle += 2*Math.PI;
        return (int)Math.round(angle / (2*Math.PI/count)) % count;
    }
    /** Starts a drag on the strip (Slide style: tapping a neighbouring slot selects it, dragging moves one item per
     *  slot width) or on the ring (Ring style: tap or slide on the circle). */
    private boolean stripBegin(float x, float y) {
        int[] info = host.integratedTouchRing();
        if (info == null || info.length < 2 || info[0] <= 0) return false;
        stripCount = info[0];
        if (info.length >= 3 && info[2] == 1) {
            int hit = ringIndexAt(x, y, stripCount);
            if (hit < 0) return false;
            stripRing = true; host.integratedRingSelect(hit);
            return true;
        }
        stripRing = false;
        int k = stripOffsetAt(x, y);
        if (k == Integer.MIN_VALUE) return false;
        // Pressing does not pick anything yet: a slide moves the focus, a plain tap picks the slot on release.
        stripStartX = x;
        stripBase = Math.max(info[1], 0);
        stripTapOffset = k; stripMoved = false;
        return true;
    }
    private void stripDrag(float x, float y) {
        if (stripRing) {
            int hit = ringIndexAt(x, y, stripCount);
            if (hit >= 0) host.integratedRingSelect(hit);
            return;
        }
        // Dragging left slides the strip left, i.e. towards the next item (like the original R button).
        if (!stripMoved && Math.abs(x - stripStartX) < getHeight()*.04f) return;
        stripMoved = true;
        stripSelect(stripBase - Math.round((x - stripStartX) / (getHeight()*.213f)));
    }
    /** ReDemake style while an ocarina song is being played: A, C-down, C-right, C-left, C-up are the five notes. */
    private boolean ocarinaNotes() { return mode == 4 && (state & 128) != 0 && (state & 1) == 0; }
    private static boolean isNoteKey(String key) {
        return key.equals("a") || key.equals("cd") || key.equals("cr") || key.equals("cl") || key.equals("fairy");
    }
    private boolean ringOpen() { return mode == 4 && (state & (1<<18)) != 0 && (state & 1) == 0; }

    // A native-touch menu owns the screen: gameplay controls hide, the layout
    // reports invisible, and touches forward to native as menu pointers. This
    // must NOT exclude Glass: Glass draws its own Back/OK bar, but it still
    // needs the gameplay controls gone and its taps forwarded.
    private boolean menuTouchActive() {
        return (state & MENU_CHROME_MASK) != 0 && (state & 1) == 0 && !editing;
    }
    // Only the Back/OK pills (and their hit rects) are suppressed under Glass.
    private boolean chromePillsActive() {
        return menuTouchActive() && (state & MENU_GLASS_BIT) == 0;
    }
    // Compact Back/OK pills in the bottom corners, inside the safe insets. Kept small so they
    // never cover the equip chips or menu content (the old 96x64 pills did).
    private void layoutChrome() {
        float width = Math.min(62*unit, Math.max(44*unit, (getWidth()-left-right-16*unit)/2));
        float height = 38*unit, bottomEdge = getHeight()-bottom;
        chromeBack.set(left, bottomEdge-height, left+width, bottomEdge);
        chromeOk.set(getWidth()-right-width, bottomEdge-height, getWidth()-right, bottomEdge);
    }
    private void drawChrome(Canvas canvas) {
        drawChromeButton(canvas, chromeBack, "Back", chromeAction == 1);
        drawChromeButton(canvas, chromeOk, "OK", chromeAction == 2);
    }
    private void drawChromeButton(Canvas canvas, RectF bounds, String label, boolean pressed) {
        float radius = bounds.height()/2;
        paint.setStyle(Paint.Style.FILL);
        paint.setColor(0x10141c | (Math.round(255*opacity*(pressed ? .95f : .78f)) << 24));
        canvas.drawRoundRect(bounds, radius, radius, paint);
        paint.setStyle(Paint.Style.STROKE); paint.setStrokeWidth((pressed ? 2.5f : 1.5f)*unit);
        paint.setColor(pressed ? 0xffffcf64 : ((Math.round(opacity*255) << 24) | 0xe6c97a));
        canvas.drawRoundRect(bounds, radius, radius, paint);
        paint.setStyle(Paint.Style.FILL); paint.setColor(Color.WHITE);
        paint.setTextAlign(Paint.Align.CENTER); paint.setTextSize(14*unit);
        canvas.drawText(label, bounds.centerX(), bounds.centerY()-(paint.ascent()+paint.descent())/2, paint);
    }
    private void sendChromePointerNormalized(float x, float y, int phase, int pointerId) {
        chromeLastX = x; chromeLastY = y;
        try { host.integratedTouchPointer(x, y, phase, pointerId); }
        catch (UnsatisfiedLinkError notYetImplemented) { }
    }
    private void sendChromePointer(float x, float y, int phase, int pointerId) {
        sendChromePointerNormalized(
                Math.max(0f, Math.min(1f, x/Math.max(1, getWidth()))),
                Math.max(0f, Math.min(1f, y/Math.max(1, getHeight()))), phase, pointerId);
    }
    // One owner finger: chrome buttons fire their action, everything else is forwarded
    // to native as a normalized pointer. Extra fingers are swallowed, and the owner's
    // release stays swallowed even if the chrome ended mid-gesture.
    private boolean chromeTouch(MotionEvent e) {
        int action = e.getActionMasked(), index = e.getActionIndex(), id = e.getPointerId(index);
        switch (action) {
            case MotionEvent.ACTION_DOWN:
            case MotionEvent.ACTION_POINTER_DOWN: {
                if (chromePointer >= 0 || !menuTouchActive()) return true;
                float x = e.getX(index), y = e.getY(index);
                chromePointer = id;
                if (chromePillsActive() && chromeBack.contains(x, y)) chromeAction = 1;
                else if (chromePillsActive() && chromeOk.contains(x, y)) chromeAction = 2;
                if (chromeAction != 0) {
                    try { host.integratedTouchMenuAction(chromeAction); }
                    catch (UnsatisfiedLinkError notYetImplemented) { }
                } else {
                    chromeForwarded = true;
                    sendChromePointer(x, y, 0, id);
                }
                invalidate();
                return true;
            }
            case MotionEvent.ACTION_MOVE: {
                if (chromeForwarded) {
                    int owner = e.findPointerIndex(chromePointer);
                    if (owner >= 0) sendChromePointer(e.getX(owner), e.getY(owner), 1, chromePointer);
                }
                return true;
            }
            case MotionEvent.ACTION_UP:
            case MotionEvent.ACTION_POINTER_UP: {
                if (id == chromePointer) {
                    if (chromeForwarded) sendChromePointer(e.getX(index), e.getY(index), 2, id);
                    chromeForwarded = false; chromePointer = -1; chromeAction = 0;
                    invalidate();
                }
                return true;
            }
            case MotionEvent.ACTION_CANCEL: {
                if (chromeForwarded) sendChromePointer(e.getX(index), e.getY(index), 3, chromePointer);
                chromeForwarded = false; chromePointer = -1; chromeAction = 0;
                invalidate();
                return true;
            }
            default:
                return true;
        }
    }

    private boolean modern() { return mode == 3 || mode == 4; }

    private void layoutControls() {
        controls.clear();
        if (getWidth() <= 0 || getHeight() <= 0 || !enabled) return;
        float density = getResources().getDisplayMetrics().density;
        unit = scale * density * Math.max(.82f, Math.min(1.35f, getHeight()/(390*density)));
        left = right = bottom = top = (modern() ? 16 : 12) * unit;
        WindowInsets insets = getRootWindowInsets();
        if (insets != null && android.os.Build.VERSION.SDK_INT >= 30) {
            android.graphics.Insets safe = insets.getInsets(WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout());
            left += safe.left; right += safe.right; top += safe.top; bottom += safe.bottom;
        }
        layoutChrome();
        final int gray = 0xff626b78, yellow = 0xffdfb52b;
        if (shown || editing) {
            if (mode == 1) {
                face("a", "A", 0x8000, 9, 0xff346bcc, .79f,.80f,52);
                face("b", "B", 0x4000, 0, 0xff38a05f, .70f,.69f,44);
                face("cl", "◀", 2, 1, yellow, .84f,.54f,36);
                face("cd", "▼", 4, 2, yellow, .90f,.66f,36);
                face("cr", "▶", 1, 3, yellow, .96f,.54f,36);
                face("cu", "▲", 8, 8, yellow, .90f,.42f,36);
                add("z", "Z", 0x2000,-1,gray,.055f,.30f,64,32,-1);
                add("l", "L", 0x20,-1,gray,.055f,.40f,64,30,-1);
                add("r", "R", 0x10,-1,gray,.945f,.30f,64,32,-1);
            } else if (mode == 2) {
                dockedFace("a", "A",0x8000,9,0xff22707b,62,64,74);
                dockedFace("b", "B",0x4000,0,0xffa13d42,158,48,58);
                dockedFace("cl", "Y",2,1,0xff715b96,124,138,58);
                dockedFace("cr", "X",1,3,0xff537397,28,144,58);
                float triggerX=(getWidth()-63*unit)/getWidth();
                add("cd", "Z",4,2,0xff764f9e,triggerX,.40f,78,46,-1);
                face("cu", "C↑", 8,8,yellow,.69f,.47f,28);
                add("z", "L",0x2000,-1,gray,63*unit/getWidth(),.30f,78,46,-1);
                add("r", "R",0x10,-1,gray,triggerX,.30f,78,46,-1);
                add("l", "Extra",0x20,-1,gray,.055f,.40f,52,27,-1);
            } else if (mode == 4) {
                // ReDemake in the reference's native GameCube dress, functions unchanged:
                // big green A (Action), red B (Put Away) left-below it, purple Y (Jump)
                // upper-left, dark X item chip (Attack; the sword/item icon anchors in its
                // centre) upper-right, wide L/R pills on top, purple Z pill under R.
                // The pills carry the ReDemake shoulder functions by key, so bindings,
                // remapping, ocarina notes and item anchors keep working: L = z key
                // (Target), LB under it = cl key (quick-select hold), R = fairy key
                // (use item, icon in the pill), Z = r key (quick item), small round
                // button under Z = cr key (next quick item). Keep the offsets in sync
                // with TouchHudLayout.h style 4.
                float W=getWidth(),H=getHeight();
                dockedFace("a","A",0x8000,9,0xff1e9e6a,64,78,82);
                dockedFace("l","B",0x20,-1,0xffc23b2e,158,58,56);
                dockedFace("b","X",0x4000,0,0xff3d4a57,22,162,60);
                dockedFace("cd","Y",4,2,0xff7b5ea7,150,140,60);
                add("z","L",0x2000,-1,0xff232a33,(left+46*unit)/W,(top+26*unit)/H,92,34,-1);
                add("cl","LB",2,1,0xff232a33,(left+42*unit)/W,(top+62*unit)/H,84,30,-1);
                add("fairy","R",8,8,0xff232a33,(W-right-46*unit)/W,(top+26*unit)/H,92,34,-1);
                add("r","Z",0x10,-1,0xff7b5ea7,(W-right-42*unit)/W,(top+62*unit)/H,84,30,-1);
                face("cr","\u25b6",1,3,0xff232a33,(W-right-42*unit)/W,(top+96*unit)/H,32);
            } else {
                // Match ReTuned's Nintendo/Modern preset in density-independent,
                // edge-anchored coordinates rather than stretching a diamond.
                float[] face=TouchLayout.modernFaceCenters(getWidth(),getHeight(),right,bottom,unit);
                face("a","A",0x8000,9,0xff426e54,face[0]/getWidth(),face[1]/getHeight(),44);
                face("b","B",0x4000,0,0xff85535b,face[2]/getWidth(),face[3]/getHeight(),44);
                face("cl","X",2,1,0xff4d6d91,face[4]/getWidth(),face[5]/getHeight(),44);
                face("cd","Y",4,2,0xff918157,face[6]/getWidth(),face[7]/getHeight(),44);
                float lx=(left+31.5f*unit)/getWidth(), rx=(getWidth()-right-31.5f*unit)/getWidth();
                add("z","ZL",0x2000,-1,gray,lx,.28f,63,34.5f,-1);
                add("l","L",0x20,-1,gray,lx,.40f,63,34.5f,-1);
                add("cr","ZR",1,3,gray,rx,.28f,63,34.5f,-1);
                add("r","R",0x10,-1,gray,rx,.40f,63,34.5f,-1);
            }
            // D-pad items use SOH's four existing extra equipment slots.
            if (modern()) {
                float padTop=TouchLayout.modernDpadTop(getHeight(),top,bottom,unit);
                if (mode == 4) // compact cross between the LB pill and the stick
                    add("pad","D-pad",0,-1,gray,(left+38*unit)/getWidth(),(top+122*unit)/getHeight(),76,76,-1);
                else
                    add("pad","D-pad",0,-1,gray,(left+42*unit)/getWidth(),(padTop+42*unit)/getHeight(),84,84,-1);
                modernDpad.set(find("pad").bounds);
                float arm=modernDpad.width()/3, armUnits=arm/unit;
                face("du","▲",0x800,4,gray,modernDpad.centerX()/getWidth(),(modernDpad.top+arm/2)/getHeight(),armUnits);
                face("dd","▼",0x400,5,gray,modernDpad.centerX()/getWidth(),(modernDpad.bottom-arm/2)/getHeight(),armUnits);
                face("dl","◀",0x200,6,gray,(modernDpad.left+arm/2)/getWidth(),modernDpad.centerY()/getHeight(),armUnits);
                face("dr","▶",0x100,7,gray,(modernDpad.right-arm/2)/getWidth(),modernDpad.centerY()/getHeight(),armUnits);
            } else {
                face("du","▲",0x800,4,gray,.12f,.43f,28);
                face("dd","▼",0x400,5,gray,.12f,.59f,28);
                face("dl","◀",0x200,6,gray,.075f,.51f,28);
                face("dr","▶",0x100,7,gray,.165f,.51f,28);
            }
            if (mode == 4) {
                // Bottom utility bar (reference): Pause, first-person look, Map page,
                // Quest Journal, Navi, Settings. Aim/Map/Journal/Navi send semantic
                // masks TouchHud_SetButton translates to real actions (plain C-up,
                // pause-to-Map, pause+Journal, Navi talk); Start keeps its binding.
                float barY=(getHeight()-bottom-21*unit)/getHeight();
                String[] barKeys={"start","aim","openmap","journal","navi","settings"};
                String[] barLabels={"Pause","Aim","Map","Journal","Navi","Settings"};
                int[] barMasks={0x1000,0x40000,0x100000,0x80000,0x20000,0};
                for (int i=0;i<barKeys.length;i++)
                    add(barKeys[i],barLabels[i],barMasks[i],-1,0xff141a24,
                            (left+(28+i*56)*unit)/getWidth(),barY,56,38,-1);
            } else {
                add("start","Start",0x1000,-1,gray,.54f,.925f,54,22,-1);
                add("settings","Settings",0,-1,gray,.43f,.925f,58,22,-1);
            }
            if (mode != 4 && (mode >= 2 || (mode == 1 && (state & 32) != 0))) {
                Control start = find("start"), settings = find("settings");
                float gap = start != null && settings != null
                        ? Math.max(8*unit,start.bounds.left-settings.bounds.right) : 8*unit;
                float mapX = start == null ? .63f : (start.bounds.right+gap+18*unit)/getWidth();
                float mapY = start == null ? .91f : start.bounds.centerY()/getHeight();
                add("map","Map",0x10000,-1,gray,mapX,mapY,36,28,-1);
                if (mode == 2 || mode == 3) { // ReDemake (4) has no Fairy/C-up footer button
                    float fairyX = settings == null ? .28f : (settings.bounds.left-gap-18*unit)/getWidth();
                    float fairyY = settings == null ? .91f : settings.bounds.centerY()/getHeight();
                    add(mode==3?"cu":"fairy","Fairy",8,8,gray,fairyX,fairyY,36,28,-1);
                }
            }
            if (mode == 4) // big left stick, clear of the D-pad above and the bar below
                add("move","Move",0,-1,gray,(left+76*unit)/getWidth(),
                        (getHeight()-bottom-118*unit)/getHeight(),140,140,0);
            else
                add("move","Move",0,-1,gray,modern()?(left+75*unit)/getWidth():.15f,
                        modern()?(getHeight()-bottom-75*unit)/getHeight():.80f,modern()?150:132,modern()?150:132,0);
            if (mode == 4) // camera stick home clear of the cluster and bar; floating
                           // touch still owns the right half, swipe-look covers the rest
                add("look","Look",0,-1,yellow,.60f,
                        (getHeight()-bottom-52*unit)/getHeight(),72,72,1);
            else if (mode != 1 || editing || (state & 16) != 0)
                add("look","Look",0,-1,gray,mode==3?.62f:.59f,mode==3?.62f:.69f,modern()?150:120,modern()?150:120,1);
        }
        face("eye","◉",0,-1,gray,modern()?(getWidth()-right-15*unit)/getWidth():.95f,
                modern()?(getHeight()-bottom-15*unit)/getHeight():.92f,modern()?30:28);
        publishLayout();
    }


    private void publishLayout() {
        java.util.Arrays.fill(anchors, 0);
        boolean naviUtilityIcon = false;
        for (Control c : controls) if (c.slot >= 0 && placement.isVisible(c.key)) {
            anchors[c.slot*3] = c.bounds.centerX()/getWidth();
            anchors[c.slot*3+1] = c.bounds.centerY()/getHeight();
            anchors[c.slot*3+2] = Math.min(c.bounds.width(), c.bounds.height())*.76f/getHeight();
            if (c.slot == 8) naviUtilityIcon = true; // icon anchors to the button bound to Navi, wherever it is
        }
        host.setRegularHudVisible(enabled && !shown && !editing);
        host.integratedTouchLayout(anchors, enabled && shown && !editing && !suspended && (state & 1) == 0 && !menuTouchActive(), naviUtilityIcon);
    }

    private void release(Control c) {
        if (c.stick == 0) host.integratedTouchStick(0,0);
        else if (c.stick == 1) host.integratedLook(0,0,false);
        else if (c.mask != 0) host.integratedTouchButton(c.mask,false);
        c.pointer = -1; c.dx = c.dy = 0;
    }
    private void cancelInputs() {
        for (int i=0;i<fingers.size();i++) release(fingers.valueAt(i));
        fingers.clear(); endSwipe();
        host.integratedTouchReset();
        // End a forwarded chrome gesture after the reset, so the cancel actually reaches native;
        // the owner id stays so its release is swallowed.
        if (chromeForwarded) {
            chromeForwarded = false;
            sendChromePointerNormalized(chromeLastX, chromeLastY, 3, chromePointer);
        }
    }
    private void move(Control c, float x, float y) {
        float radius = Math.min(c.bounds.width(),c.bounds.height())*.34f;
        c.dx=(x-c.cx)/radius; c.dy=(y-c.cy)/radius;
        float length=(float)Math.hypot(c.dx,c.dy);
        if(length>1){c.dx/=length;c.dy/=length;}
        if(c.stick==0) host.integratedTouchStick(Math.round(c.dx*85),Math.round(-c.dy*85));
        else host.integratedLook(c.dx,c.dy,true);
    }
    private boolean isFloating(Control c) {
        return c.stick == 0 ? floatingLeft : c.stick == 1 && floatingRight;
    }

    private void drawDiamond(Canvas canvas, float cx, float cy, float r, int color) {
        android.graphics.Path path = new android.graphics.Path();
        path.moveTo(cx, cy - r); path.lineTo(cx + r, cy); path.lineTo(cx, cy + r); path.lineTo(cx - r, cy);
        path.close();
        paint.setStyle(Paint.Style.FILL); paint.setColor(color); canvas.drawPath(path, paint);
    }


    private void drawTriangle(Canvas canvas, float cx, float cy, float r, double angle, int color) {
        android.graphics.Path path = new android.graphics.Path();
        for (int i = 0; i < 3; i++) {
            double a = angle + i * 2 * Math.PI / 3;
            float x = cx + (float) Math.cos(a) * r, y = cy + (float) Math.sin(a) * r;
            if (i == 0) path.moveTo(x, y); else path.lineTo(x, y);
        }
        path.close();
        paint.setStyle(Paint.Style.STROKE); paint.setStrokeWidth(1.2f * unit); paint.setColor(color);
        canvas.drawPath(path, paint);
    }

    private void drawOrnamentChip(Canvas canvas, Control c, boolean down, int alpha, boolean hasContent,
                                  boolean footer, boolean round, boolean transparentBase) {
        float cx = c.bounds.centerX(), cy = c.bounds.centerY();
        float r = Math.min(c.bounds.width(), c.bounds.height()) / 2f;
        boolean face = c.label.length() == 1 && "ABXY".contains(c.label);
        int fill = down ? 0x3a4a34 : face ? (c.color & 0xffffff) : footer ? 0x141a24 : 0x10141c;
        int fillAlpha = hasContent ? Math.min(alpha, 40) : face ? Math.round(alpha * .58f) : Math.round(alpha * .8f);
        paint.setStyle(Paint.Style.FILL);
        paint.setColor(fill | (fillAlpha << 24));
        if (transparentBase) paint.setColor(Color.TRANSPARENT);
        if (round) canvas.drawOval(c.bounds, paint);
        else canvas.drawRoundRect(c.bounds, c.bounds.height() / 2, c.bounds.height() / 2, paint);
        if (transparentBase) return;
        int gold = (Math.round(opacity * 255) << 24) | 0xe6c97a;
        paint.setStyle(Paint.Style.STROKE);
        paint.setStrokeWidth((selected.equals(c.key) ? 3 : 1.8f) * unit);
        paint.setColor(editing && selected.equals(c.key) ? 0xffffcf64 : gold);
        if (round) canvas.drawOval(c.bounds, paint);
        else canvas.drawRoundRect(c.bounds, c.bounds.height() / 2, c.bounds.height() / 2, paint);
        // Inner gold ring + style accent ring (round chips) / inset border (pills).
        RectF inset = new RectF(c.bounds);
        inset.inset(3.2f * unit, 3.2f * unit);
        paint.setStrokeWidth(1f * unit);
        paint.setColor((Math.round(opacity * 190) << 24) | 0xc9a24d);
        if (round) canvas.drawOval(inset, paint);
        else canvas.drawRoundRect(inset, inset.height() / 2, inset.height() / 2, paint);
        if (round && c.stick < 0) {
            paint.setColor((Math.round(opacity * 210) << 24) | (c.color & 0xffffff));
            canvas.drawCircle(cx, cy, r - 6f * unit, paint);
            drawDiamond(canvas, cx, c.bounds.top + 1.5f * unit, 3f * unit, gold);
            drawDiamond(canvas, cx, c.bounds.bottom - 1.5f * unit, 3f * unit, gold);
            // Ornament ring: small triangles at the cardinal points, Triforce
            // trio crowning the big attack button.
            for (int i = 0; i < 4; i++) {
                double a = i * Math.PI / 2;
                drawTriangle(canvas, cx + (float) Math.cos(a) * (r - 1f * unit),
                        cy + (float) Math.sin(a) * (r - 1f * unit), 3.4f * unit, a, gold);
            }
            if (c.bounds.width() >= 64 * unit) {
                float tr = 4.2f * unit, ty = c.bounds.top - 2f * unit;
                drawTriangle(canvas, cx, ty - tr * .6f, tr, -Math.PI / 2, gold);
                drawTriangle(canvas, cx - tr * .95f, ty + tr * .7f, tr, -Math.PI / 2, gold);
                drawTriangle(canvas, cx + tr * .95f, ty + tr * .7f, tr, -Math.PI / 2, gold);
            }
        } else if (!round) {
            drawDiamond(canvas, c.bounds.left + 7f * unit, cy, 2.6f * unit, gold);
            drawDiamond(canvas, c.bounds.right - 7f * unit, cy, 2.6f * unit, gold);
        }
        if (c.stick >= 0) {
            // Tick marks around the stick base.
            paint.setStyle(Paint.Style.STROKE); paint.setStrokeWidth(1.4f * unit); paint.setColor(gold);
            for (int i = 0; i < 4; i++) {
                double a = i * Math.PI / 2;
                drawTriangle(canvas, cx + (float) Math.cos(a) * (r - 4f * unit),
                        cy + (float) Math.sin(a) * (r - 4f * unit), 5f * unit, a, gold);
            }
            for (int i = 0; i < 8; i++) {
                double a = i * Math.PI / 4;
                float x1 = cx + (float) Math.cos(a) * (r - 7f * unit);
                float y1 = cy + (float) Math.sin(a) * (r - 7f * unit);
                float x2 = cx + (float) Math.cos(a) * (r - 3f * unit);
                float y2 = cy + (float) Math.sin(a) * (r - 3f * unit);
                canvas.drawLine(x1, y1, x2, y2, paint);
            }
        }
    }

    // ReDemake (mode 4) draws plain GameCube shapes instead of the ornate gold chips:
    // green A, red B, purple Y, dark X item chip, dark L/R pills, purple Z pill,
    // octagon Move gate, bottom utility bar. Other styles keep drawOrnamentChip.
    private static boolean isBarKey(String key) {
        return key.equals("start") || key.equals("aim") || key.equals("openmap") ||
               key.equals("journal") || key.equals("navi") || key.equals("settings");
    }
    // One dark rounded bar behind the six utility segments (reference bottom bar).
    private void drawBottomBar(Canvas canvas) {
        if (mode != 4 || editing || ocarinaNotes() || (state & 1) != 0) return;
        RectF bar = null;
        for (Control c : controls) if (isBarKey(c.key) && placement.isVisible(c.key)) {
            if (bar == null) bar = new RectF(c.bounds); else bar.union(c.bounds);
        }
        if (bar == null) return;
        bar.inset(-3*unit, -3*unit);
        paint.setStyle(Paint.Style.FILL);
        paint.setColor((Math.round(opacity*215) << 24) | 0x10141c);
        canvas.drawRoundRect(bar, 12*unit, 12*unit, paint);
        paint.setStyle(Paint.Style.STROKE); paint.setStrokeWidth(1.2f*unit);
        paint.setColor((Math.round(opacity*160) << 24) | 0x8a919c);
        canvas.drawRoundRect(bar, 12*unit, 12*unit, paint);
        paint.setStyle(Paint.Style.FILL);
    }
    // Vector icons for the bar segments: pause bars, eye, folded map, journal
    // book, Navi sparkle, settings grid. Drawn, not font glyphs, so they render
    // the same with or without the Material Symbols asset.
    private void drawBarSegment(Canvas canvas, Control c) {
        float cx = c.bounds.centerX(), cy = c.bounds.centerY() - 6*unit, r = 8*unit;
        paint.setStyle(Paint.Style.STROKE); paint.setStrokeWidth(1.8f*unit);
        paint.setColor(Color.WHITE);
        switch (c.key) {
            case "start":
                paint.setStyle(Paint.Style.FILL);
                canvas.drawRect(cx-5*unit, cy-r, cx-1.5f*unit, cy+r, paint);
                canvas.drawRect(cx+1.5f*unit, cy-r, cx+5*unit, cy+r, paint);
                break;
            case "aim": // eye: outline + pupil
                canvas.drawOval(new RectF(cx-r*1.3f, cy-r*.75f, cx+r*1.3f, cy+r*.75f), paint);
                paint.setStyle(Paint.Style.FILL);
                canvas.drawCircle(cx, cy, 3*unit, paint);
                break;
            case "openmap": // folded map: outline + two fold lines
                canvas.drawRect(cx-r, cy-r*.8f, cx+r, cy+r*.8f, paint);
                canvas.drawLine(cx-r/3, cy-r*.8f, cx-r/3, cy+r*.8f, paint);
                canvas.drawLine(cx+r/3, cy-r*.8f, cx+r/3, cy+r*.8f, paint);
                break;
            case "journal": // book: cover + spine
                canvas.drawRect(cx-r*.8f, cy-r, cx+r*.8f, cy+r, paint);
                canvas.drawLine(cx-r*.35f, cy-r, cx-r*.35f, cy+r, paint);
                break;
            case "navi": { // four-point fairy sparkle
                android.graphics.Path star = new android.graphics.Path();
                star.moveTo(cx, cy-r); star.lineTo(cx+2.5f*unit, cy-2.5f*unit);
                star.lineTo(cx+r, cy); star.lineTo(cx+2.5f*unit, cy+2.5f*unit);
                star.lineTo(cx, cy+r); star.lineTo(cx-2.5f*unit, cy+2.5f*unit);
                star.lineTo(cx-r, cy); star.lineTo(cx-2.5f*unit, cy-2.5f*unit);
                star.close();
                paint.setStyle(Paint.Style.FILL); paint.setColor(0xffffdf79);
                canvas.drawPath(star, paint);
                break;
            }
            default: // settings: 3x3 grid
                paint.setStyle(Paint.Style.FILL);
                for (int gx=-1; gx<=1; gx++) for (int gy=-1; gy<=1; gy++)
                    canvas.drawCircle(cx+gx*6*unit, cy+gy*6*unit, 1.8f*unit, paint);
                break;
        }
        paint.setStyle(Paint.Style.FILL); paint.setColor(Color.WHITE);
        paint.setTextAlign(Paint.Align.CENTER); paint.setTextSize(9*unit);
        float fit = paint.measureText(c.label);
        if (fit > c.bounds.width()-6*unit)
            paint.setTextSize(paint.getTextSize()*(c.bounds.width()-6*unit)/fit);
        canvas.drawText(c.label, cx, c.bounds.bottom-4*unit-paint.descent(), paint);
    }
    private void drawGameCubeShape(Canvas canvas, Control c) {
        if (c.stick == 0) { // octagon gate for the main stick
            float cx = c.bounds.centerX(), cy = c.bounds.centerY();
            float r = Math.min(c.bounds.width(), c.bounds.height()) / 2f;
            android.graphics.Path path = new android.graphics.Path();
            for (int i = 0; i < 8; i++) {
                double a = Math.PI / 8 + i * Math.PI / 4;
                float x = cx + (float) Math.cos(a) * r, y = cy + (float) Math.sin(a) * r;
                if (i == 0) path.moveTo(x, y); else path.lineTo(x, y);
            }
            path.close(); canvas.drawPath(path, paint);
        } else if (isBarKey(c.key)) { // bottom-bar segment
            canvas.drawRoundRect(c.bounds, 9*unit, 9*unit, paint);
        } else if (c.bounds.width() > c.bounds.height() * 1.4f) { // shoulder pills
            float radius = c.bounds.height() / 2f;
            canvas.drawRoundRect(c.bounds, radius, radius, paint);
        } else {
            canvas.drawOval(c.bounds, paint);
        }
    }
    private void drawGameCubeChip(Canvas canvas, Control c, boolean down, int alpha, boolean hasContent) {
        int fillAlpha = editing || c.stick >= 0 ? alpha
                : hasContent ? Math.min(alpha, 40) : Math.max(alpha, Math.round(opacity * 205));
        paint.setStyle(Paint.Style.FILL);
        paint.setColor((c.color & 0xffffff) | (fillAlpha << 24));
        drawGameCubeShape(canvas, c);
        if (down && !editing) {
            paint.setColor(0x40ffffff);
            drawGameCubeShape(canvas, c);
        }
        paint.setStyle(Paint.Style.STROKE);
        paint.setStrokeWidth((editing && selected.equals(c.key) ? 3 : 1.6f) * unit);
        paint.setColor(editing && selected.equals(c.key) ? 0xffffcf64
                : (Math.round(opacity * 230) << 24) | 0x20262e);
        drawGameCubeShape(canvas, c);
        paint.setStyle(Paint.Style.FILL);
    }
    // Short function word for the bound action, drawn on the button itself so no
    // separate hint bar is needed. Follows remapping because it reads c.action.
    private static String actionWord(Control c) {
        switch (c.action) {
            case 1: return "Action";
            case 2: return "Attack";
            case 3: return "Target";
            case 4: return "Shield";
            case 5: return "Navi";
            case 6: case 8: return c.key.equals("cl") || c.key.equals("r") || c.key.equals("cr") ? "Quick" : "Item";
            case 7: return "Item";
            case 9: return "Put Away";
            case 10: return "Look";
            case 11: return "Pause";
            case 16: return "Map";
            case 17: return "Jump";
            case 20: return "Sprint";
            default: return null;
        }
    }
    private void drawGameCubeLabel(Canvas canvas, Control c, boolean hasContent) {
        String word = actionWord(c);
        String text = c.label;
        if (ocarinaNotes()) { // note letters replace the pad button while playing
            switch (c.key) {
                case "a": text = "D"; word = null; break;
                case "cd": text = "F"; word = null; break;
                case "cr": text = "A"; word = null; break;
                case "cl": text = "B"; word = null; break;
                case "fairy": text = "D\u2191"; word = null; break;
                default: break;
            }
        }
        float cx = c.bounds.centerX(), cy = c.bounds.centerY();
        paint.setStyle(Paint.Style.FILL); paint.setColor(Color.WHITE);
        paint.setTextAlign(Paint.Align.CENTER);
        boolean pill = c.key.equals("cl") || c.key.equals("z") || c.key.equals("r") || c.key.equals("fairy");
        if (pill) {
            String line = word == null ? text : text + " " + word;
            paint.setTextSize(13*unit);
            if (hasContent) { // live item icon in the middle (R/Z pills); label on the rim
                paint.setTextAlign(Paint.Align.LEFT);
                canvas.drawText(text, c.bounds.left + 8*unit, cy-(paint.ascent()+paint.descent())/2, paint);
                paint.setTextAlign(Paint.Align.CENTER);
                return;
            }
            float fit = paint.measureText(line);
            if (fit > c.bounds.width() - 10*unit) paint.setTextSize(paint.getTextSize()*(c.bounds.width()-10*unit)/fit);
            canvas.drawText(line, cx, cy-(paint.ascent()+paint.descent())/2, paint);
            return;
        }
        if (hasContent) { // live item icon owns the centre; letter sits on the rim
            paint.setTextSize(12*unit);
            canvas.drawText(text, cx, c.bounds.bottom - 4*unit - paint.descent(), paint);
            return;
        }
        float letterSize = Math.min(c.bounds.width(), c.bounds.height()) * .40f;
        paint.setTextSize(letterSize);
        float letterY = word == null ? cy-(paint.ascent()+paint.descent())/2
                : cy - 2*unit - paint.descent();
        canvas.drawText(text, cx, letterY, paint);
        if (word != null) {
            paint.setTextSize(10.5f*unit);
            float fit = paint.measureText(word);
            if (fit > c.bounds.width() - 6*unit) paint.setTextSize(paint.getTextSize()*(c.bounds.width()-6*unit)/fit);
            canvas.drawText(word, cx, cy + 12*unit - paint.descent(), paint);
        }
    }

    private static boolean isDpadDirection(String key) {
        return key.equals("du") || key.equals("dd") || key.equals("dl") || key.equals("dr");
    }
    private boolean controlVisible(String key) {
        return key.equals("pad") ? placement.isDpadVisible() : placement.isVisible(key);
    }
    private void drawModernDpad(Canvas canvas) {
        if (!modern() || !(shown || editing) || (!editing && ((state&1)!=0 || !placement.isDpadVisible()))) return;
        float alpha = editing ? (placement.isDpadVisible() ? .75f : .25f) : opacity;
        if (alpha != lastDpadOpacity) {
            lastDpadOpacity=alpha;
            dpadOpacityFilter=new ColorMatrixColorFilter(new ColorMatrix(new float[]{
                1,0,0,0,0, 0,1,0,0,0, 0,0,1,0,0, 0,0,0,alpha/.28f,0}));
        }
        Drawable cross=!editing && (state&0xf000)!=0 ? modernCrossItems : modernCross;
        cross.setBounds(Math.round(modernDpad.left),Math.round(modernDpad.top),Math.round(modernDpad.right),Math.round(modernDpad.bottom));
        cross.setColorFilter(dpadOpacityFilter);
        int save=canvas.save();
        if (!editing) for(Control c:controls) if(isDpadDirection(c.key)&&!placement.isVisible(c.key)) canvas.clipOutRect(c.bounds);
        cross.draw(canvas);canvas.restoreToCount(save);
    }
    @Override protected void onSizeChanged(int w,int h,int ow,int oh) { cancelInputs(); layoutControls(); }
    @Override protected void onDraw(Canvas canvas) {
        super.onDraw(canvas);
        if (!enabled || suspended) return;
        int next = host.integratedTouchState();
        if (next != state) {
            // Icon/action changes affect lettering, not pointer ownership or held input.
            // Menu chrome transitions (bits 19-22) are scene changes too: they cancel
            // held gameplay input and any forwarded chrome pointer.
            boolean sceneChanged = ((next ^ state) & (1 | 2 | 64 | MENU_CHROME_MASK | MENU_GLASS_BIT)) != 0;
            if (((next ^ state) & (8|64|128)) != 0) bindings = host.integratedTouchBindings(mode);
            state=next;
            if (sceneChanged) { cancelInputs(); layoutControls(); }
        }
        if (menuTouchActive()) {
            if (chromePillsActive()) drawChrome(canvas);
            publishLayout(); postInvalidateOnAnimation();
            return;
        }
        if (editing) { paint.setColor(0xee080b12); canvas.drawRect(0,0,getWidth(),getHeight(),paint); }
        drawModernDpad(canvas);
        drawBottomBar(canvas);
        for (Control c : controls) {
            if (modern() && (c.key.equals("pad") || isDpadDirection(c.key))) continue;
            boolean visible = controlVisible(c.key);
            if (!editing && !visible) continue;
            // The N64 layout keeps its original C-buttons; free camera is a
            // touch-only right-side region with no circle or knob drawn in play.
            if (!editing && mode == 1 && c.stick == 1) continue;
            if (!editing && (state&1)!=0 && !c.key.equals("settings") && !c.key.equals("eye")) continue;
            if (!editing && ocarinaNotes() && !isNoteKey(c.key) && c.stick < 0 && !c.key.equals("settings") &&
                    !c.key.equals("eye") && !c.key.equals("start") && !c.key.equals("map") && !c.key.equals("pad") &&
                    !isDpadDirection(c.key)) continue; // only the note buttons stay while playing
            boolean down=c.pointer>=0;
            // ReDemake shows the GameCube stick bases even while the sticks float:
            // the base is a ghost at its home position, touch still floats.
            boolean ghostStick = mode==4 && c.stick==0 && !editing && isFloating(c) && !down && !transparentSticks;
            if(c.stick>=0 && !editing && isFloating(c) && !down && !ghostStick) continue;
            // Item-bearing centers remain transparent so native HD icon textures show through.
            boolean hasContent = !editing && c.slot >= 0 && (state & (1 << (8+c.slot))) != 0;
            boolean footer = c.key.equals("settings") || c.key.equals("start") || c.key.equals("map");
            int alpha = editing ? (visible ? 190 : 45)
                    : Math.round(255 * opacity * (hasContent ? .12f : footer ? .34f : .58f));
            boolean transparentBase = c.stick >= 0 && (transparentSticks || isFloating(c)) && !editing && !ghostStick;
            if (transparentBase) alpha = 0;
            if (ghostStick) alpha = Math.round(opacity * 90);
            boolean round = c.stick>=0 || Math.abs(c.bounds.width()-c.bounds.height())<.5f;
            if (mode == 4 && !transparentBase) drawGameCubeChip(canvas, c, down, alpha, hasContent);
            else drawOrnamentChip(canvas, c, down, alpha, hasContent, footer, round, transparentBase);
            boolean gcLabel = mode == 4 && !editing && c.stick < 0 && !(c.key.equals("fairy") && c.slot == 8)
                    && (c.key.equals("a") || c.key.equals("b") || c.key.equals("cd") || c.key.equals("l")
                        || c.key.equals("cl") || c.key.equals("z") || c.key.equals("r")
                        || c.key.equals("fairy") || c.key.equals("cr"));
            paint.setStyle(Paint.Style.FILL);paint.setColor(Color.WHITE);
            float buttonScale = Math.min(c.bounds.width(),c.bounds.height()) / (c.key.equals("a") && mode==2 ? 74*unit : 58*unit);
            boolean faceLetter = (c.slot >= 0 || c.mask == 0x01000000) && c.label.length() == 1;
            paint.setTextAlign(hasContent ? Paint.Align.RIGHT : Paint.Align.CENTER);
            paint.setTextSize((faceLetter ? (hasContent ? 13 : c.key.equals("a") && mode==2 ? 31 : 24)*buttonScale : 13)*unit);
            if(c.stick>=0&&!editing) {
                float baseX = ghostStick ? c.bounds.centerX() : c.cx;
                float baseY = ghostStick ? c.bounds.centerY() : c.cy;
                float knobX = baseX+(ghostStick?0:c.dx*c.bounds.width()*.34f);
                float knobY = baseY+(ghostStick?0:c.dy*c.bounds.height()*.34f);
                int knobFill = mode==4 ? (c.stick==1 ? 0xdfb52b : 0x4a5158) : 0x1a2029;
                int knobRing = mode==4 ? 0x20262e : 0xe6c97a;
                paint.setColor((Math.round(opacity*(ghostStick?150:235))<<24)|knobFill);
                canvas.drawCircle(knobX,knobY,13*unit,paint);
                paint.setStyle(Paint.Style.STROKE);paint.setStrokeWidth(1.6f*unit);
                paint.setColor((Math.round(opacity*255)<<24)|knobRing);
                canvas.drawCircle(knobX,knobY,13*unit,paint);
                if (mode != 4) {
                    canvas.drawCircle(knobX,knobY,9.5f*unit,paint);
                    drawDiamond(canvas,knobX,knobY,3.2f*unit,
                            (Math.round(opacity*255)<<24)|0xe6c97a);
                }
                paint.setStyle(Paint.Style.FILL);paint.setColor(Color.WHITE);
                if (mode==4 && !transparentBase && (c.stick==0 || !isFloating(c))) {
                    paint.setTextAlign(Paint.Align.CENTER);paint.setTextSize(10.5f*unit);
                    canvas.drawText(c.label,baseX,baseY+Math.min(c.bounds.width(),c.bounds.height())*.36f-paint.descent(),paint);
                }
            } else if (mode == 4 && !editing && isBarKey(c.key)) {
                drawBarSegment(canvas,c);
            } else if (gcLabel) {
                drawGameCubeLabel(canvas,c,hasContent);
            } else if ((c.key.equals("fairy") || c.key.equals("map") || (mode==3&&c.key.equals("cu"))) && (c.slot == 8 || c.mask == 0x10000)) {
                Typeface letters = paint.getTypeface();
                if (iconTypeface != null) paint.setTypeface(iconTypeface);
                paint.setTextAlign(Paint.Align.CENTER);
                paint.setTextSize(Math.min(c.bounds.width(), c.bounds.height()) * .72f);
                paint.setColor(c.slot == 8 && hasContent ? 0xffffdf79 : Color.WHITE);
                String glyph = iconTypeface == null ? (c.slot == 8 ? "✦" : "▧") : (c.slot == 8 ? "\ue65f" : "\ue55b");
                canvas.drawText(glyph,c.bounds.centerX(),c.bounds.centerY()-(paint.ascent()+paint.descent())/2,paint);
                paint.setTypeface(letters);
            } else if (!(hasContent && c.key.equals("fairy"))) {
                float y=hasContent?c.bounds.bottom-6*unit*buttonScale-paint.descent():c.bounds.centerY()-(paint.ascent()+paint.descent())/2;
                float x=hasContent?c.bounds.right-6*unit*buttonScale:c.bounds.centerX();
                canvas.drawText(c.label + (editing&&!visible?" (off)":""),x,y,paint);
            }
        }
        if(editing) {
            paint.setTextAlign(Paint.Align.CENTER);
            Control selectedControl = find(selected);
            if (selectedControl != null) {
                RectF frame = new RectF(selectedControl.bounds);
                frame.inset(-4*unit,-4*unit);
                paint.setStyle(Paint.Style.STROKE);paint.setStrokeWidth(1.5f*unit);paint.setColor(0xffffcf64);
                canvas.drawRect(frame,paint);
                paint.setStyle(Paint.Style.FILL);
                for(int corner=0;corner<4;corner++) {
                    float x=(corner&1)==0?frame.left:frame.right;
                    float y=(corner&2)==0?frame.top:frame.bottom;
                    paint.setColor(0xff273340);canvas.drawCircle(x,y,8*unit,paint);
                    paint.setStyle(Paint.Style.STROKE);paint.setColor(0xffffcf64);canvas.drawCircle(x,y,8*unit,paint);
                    paint.setStyle(Paint.Style.FILL);
                }
            }
            boolean canHide = !selected.isEmpty() && !selected.equals("settings") && !selected.equals("eye");
            String[] names={"Save","Add",canHide&&!controlVisible(selected)?"Show":"Remove","-","+","Reset","Cancel"};
            float panelUnit = Math.min(unit, getWidth()/500f);
            float gap=6*panelUnit,width=Math.min(84*panelUnit,(getWidth()-left-right-6*gap)/7);
            float start=(getWidth()-7*width-6*gap)/2, panelY=top+32*panelUnit;
            for(int i=0;i<7;i++) {
                RectF b=editorButtons[i];b.set(start+i*(width+gap),panelY,start+i*(width+gap)+width,panelY+40*panelUnit);
                paint.setColor(i==0?0xff66572c:(i==2&&!canHide)||((i==3||i==4)&&selected.isEmpty())?0xff20252d:0xff141a24);
                canvas.drawRoundRect(b,b.height()/2,b.height()/2,paint);
                paint.setStyle(Paint.Style.STROKE);paint.setStrokeWidth(1.2f*unit);paint.setColor(0xffe6c97a);
                canvas.drawRoundRect(b,b.height()/2,b.height()/2,paint);paint.setStyle(Paint.Style.FILL);
                paint.setColor((i==2&&!canHide)||((i==3||i==4)&&selected.isEmpty())?0xff888888:Color.WHITE);paint.setTextSize(14*panelUnit);
                float textWidth=paint.measureText(names[i]);
                if(textWidth>width-10*panelUnit)paint.setTextSize(paint.getTextSize()*(width-10*panelUnit)/textWidth);
                canvas.drawText(names[i],b.centerX(),b.centerY()-(paint.ascent()+paint.descent())/2,paint);
            }
            paint.setColor(Color.WHITE);paint.setTextSize(12*panelUnit);
            canvas.drawText(selectedControl==null?"Drag to move · Add/Remove controls · -/+ or corner handles resize":
                    "Selected: "+controlName(selectedControl)+" · "+(controlVisible(selected)?"On":"Off"),
                    getWidth()/2,panelY-12*panelUnit,paint);
        }
        publishLayout(); postInvalidateOnAnimation();
    }

    private boolean editorTouch(MotionEvent e) {
        int action=e.getActionMasked();
        if(action==MotionEvent.ACTION_DOWN) {
            float x=e.getX(),y=e.getY();
            for(int i=0;i<7;i++)if(editorButtons[i].contains(x,y)) {
                if(i==0)finishEditing(true);
                else if(i==1)addHiddenControl();
                else if(i==2)toggleSelectedVisibility();
                else if(i==3)resizeSelected(0.9f);
                else if(i==4)resizeSelected(1.1f);
                else if(i==5){placement.clear();selected="";layoutControls();}
                else if(i==6)finishEditing(false);
                invalidate();return true;
            }
            dragged=null;resizeCorner=-1;gestureStart=placement.copy();
            Control current=find(selected);
            if(current!=null) {
                RectF frame=new RectF(current.bounds);frame.inset(-4*unit,-4*unit);
                for(int corner=0;corner<4;corner++) {
                    float hx=(corner&1)==0?frame.left:frame.right;
                    float hy=(corner&2)==0?frame.top:frame.bottom;
                    if(Math.hypot(x-hx,y-hy)<=16*unit) {
                        dragged=current;resizeCorner=corner;dragPointer=e.getPointerId(0);
                        resizeStartX=x;resizeStartY=y;resizeWidth=current.bounds.width();resizeHeight=current.bounds.height();
                        float[] old=placement.get(selected);resizeScale=old==null?1:old[2];
                        fixedX=(corner&1)==0?current.bounds.right:current.bounds.left;
                        fixedY=(corner&2)==0?current.bounds.bottom:current.bounds.top;
                        return true;
                    }
                }
            }
            for(Control c:controls)if(c.stick<0&&c.bounds.contains(x,y)){dragged=c;break;}
            if(dragged==null)for(Control c:controls)if(c.bounds.contains(x,y)){dragged=c;break;}
            if(dragged!=null){selected=dragged.key;dragPointer=e.getPointerId(0);dragX=x-dragged.bounds.centerX();dragY=y-dragged.bounds.centerY();}
        } else if(action==MotionEvent.ACTION_MOVE && dragged!=null) {
            int index=e.findPointerIndex(dragPointer);
            if(index>=0) {
                if(resizeCorner>=0) {
                    float sx=(resizeCorner&1)==0?-1:1,sy=(resizeCorner&2)==0?-1:1;
                    float next=TouchLayout.resizedScale(resizeScale,resizeWidth,resizeHeight,
                            resizeWidth+sx*(e.getX(index)-resizeStartX),resizeHeight+sy*(e.getY(index)-resizeStartY));
                    float ratio=next/resizeScale;
                    placement.set(selected,(fixedX+sx*resizeWidth*ratio/2)/getWidth(),
                            (fixedY+sy*resizeHeight*ratio/2)/getHeight(),next);
                } else {
                    float[] old=placement.get(selected);
                    float cx=e.getX(index)-dragX, cy=e.getY(index)-dragY;
                    if (Math.abs(cx-getWidth()/2f)<8*unit) cx=getWidth()/2f;
                    if (Math.abs(cy-getHeight()/2f)<8*unit) cy=getHeight()/2f;
                    placement.set(selected,cx/getWidth(),cy/getHeight(),old==null?1:old[2]);
                }
                layoutControls();
            }
        } else if(action==MotionEvent.ACTION_UP||action==MotionEvent.ACTION_CANCEL ||
                (action==MotionEvent.ACTION_POINTER_UP&&e.getPointerId(e.getActionIndex())==dragPointer)) {
            if(action==MotionEvent.ACTION_CANCEL&&gestureStart!=null){placement=gestureStart;layoutControls();}
            dragged=null;dragPointer=-1;resizeCorner=-1;gestureStart=null;
        }
        invalidate();return true;
    }
    private String controlName(Control c) {
        if (mode >= 2) return c.label;
        switch(c.key) {
            case "cu": return "C-up / Navi"; case "cl": return "C-left";
            case "cd": return "C-down"; case "cr": return "C-right";
            case "du": return "D-pad up"; case "dd": return "D-pad down";
            case "dl": return "D-pad left"; case "dr": return "D-pad right";
            default: return c.label;
        }
    }
    // Add: bring back the next removed control (and select it for placing).
    private void addHiddenControl() {
        for (Control c : controls) {
            if (!controlVisible(c.key) && !c.key.equals("settings") && !c.key.equals("eye")) {
                selected = c.key;
                if (c.key.equals("pad")) placement.setDpadVisible(true);
                else placement.setVisible(c.key, true);
                layoutControls(); invalidate();
                announceForAccessibility("Added " + controlName(c));
                return;
            }
        }
        announceForAccessibility("No removed controls to add");
    }
    private void resizeSelected(float factor) {
        Control c = find(selected);
        if (!editing || c == null) return;
        float[] old = placement.get(selected);
        float scale = Math.max(.5f, Math.min(2f, (old == null ? 1 : old[2]) * factor));
        placement.set(selected, c.bounds.centerX()/getWidth(), c.bounds.centerY()/getHeight(), scale);
        layoutControls(); invalidate();
        announceForAccessibility(controlName(c) + " size " + Math.round(scale*100) + "%");
    }
    private void toggleSelectedVisibility() {
        final String key=selected;
        Control c=find(key);
        if(!editing||c==null||key.equals("settings")||key.equals("eye"))return;
        boolean visible=!controlVisible(key);
        if(key.equals("pad")) {
            placement.setDpadVisible(visible);
        } else {
            placement.setVisible(key,visible);
        }
        layoutControls();invalidate();
        announceForAccessibility((visible?"Shown ":"Hidden ")+controlName(c));
    }
    private Control find(String key){for(Control c:controls)if(c.key.equals(key))return c;return null;}
    @Override public boolean onTouchEvent(MotionEvent e) {
        if(!enabled||suspended)return false;
        if(e.getActionMasked()==MotionEvent.ACTION_DOWN&&chromePointer>=0){
            // A fresh gesture means the previous chrome release was never delivered (e.g. suspend).
            if(chromeForwarded){chromeForwarded=false;sendChromePointerNormalized(chromeLastX,chromeLastY,3,chromePointer);}
            chromePointer=-1;chromeAction=0;
        }
        if(editing)return editorTouch(e);
        if(menuTouchActive()||chromePointer>=0)return chromeTouch(e);
        int action=e.getActionMasked(),index=e.getActionIndex(),id=e.getPointerId(index);
        if(action==MotionEvent.ACTION_DOWN||action==MotionEvent.ACTION_POINTER_DOWN) {
            float x=e.getX(index),y=e.getY(index);Control chosen=null;
            for(Control c:controls)if(!c.key.equals("pad")&&placement.isVisible(c.key)&&c.stick<0&&c.pointer<0&&c.bounds.contains(x,y)&&
                    ((state&1)==0||c.key.equals("settings")||c.key.equals("eye"))){chosen=c;break;}
            if(chosen==null && ringOpen() && ringPointer<0){
                if(stripBegin(x,y)){ringPointer=id;return true;}
            }
            // Fixed sticks use their editable bounds. Floating sticks use their
            // screen side, not the decorative/editor circle's old hit rectangle.
            if(chosen==null && (state&1)==0)for(Control c:controls)
                if(placement.isVisible(c.key)&&c.stick>=0&&!isFloating(c)&&c.pointer<0&&c.bounds.contains(x,y)){chosen=c;break;}
            if(chosen==null && (state&1)==0)for(Control c:controls)
                if(placement.isVisible(c.key)&&c.stick>=0&&isFloating(c)&&c.pointer<0&&
                        TouchLayout.floatingStickContains(c.stick,x/getWidth(),y/getHeight())){chosen=c;break;}
            if(chosen==null){
                if(swipeLook&&(state&1)==0&&swipePointer<0){
                    swipePointer=id;swipeLastX=x;swipeLastY=y;swipePendX=0;swipePendY=0;
                    postOnAnimation(swipeTick);return true;
                }
                return fingers.size()>0;
            }
            if(chosen.key.equals("eye")){cancelInputs();shown=!shown;layoutControls();return true;}
            if(chosen.key.equals("settings")){cancelInputs();host.nativeGamepadBackPressed();return true;}
            chosen.pointer=id;fingers.put(id,chosen);
            if(chosen.stick>=0){if(isFloating(chosen)){chosen.cx=x;chosen.cy=y;}move(chosen,x,y);}
            else if((state&1)!=0)host.integratedMenuButton(chosen.mask,true);
            else host.integratedTouchButton(chosen.mask,true);
            invalidate();return true;
        }
        if(swipePointer>=0){
            if(action==MotionEvent.ACTION_MOVE){
                int si=e.findPointerIndex(swipePointer);
                if(si>=0){swipePendX+=e.getX(si)-swipeLastX;swipePendY+=e.getY(si)-swipeLastY;swipeLastX=e.getX(si);swipeLastY=e.getY(si);}
            }else if((action==MotionEvent.ACTION_UP||action==MotionEvent.ACTION_POINTER_UP)&&id==swipePointer){
                endSwipe();return true;
            }
        }
        if(action==MotionEvent.ACTION_MOVE){
            for(int i=0;i<e.getPointerCount();i++){
                Control c=fingers.get(e.getPointerId(i));if(c!=null&&c.stick>=0)move(c,e.getX(i),e.getY(i));
                if(ringOpen()){
                    // A second finger taps a slot or drags along the strip while LB stays held.
                    if(e.getPointerId(i)==ringPointer)stripDrag(e.getX(i),e.getY(i));
                }
            }
            invalidate();return fingers.size()>0||ringPointer>=0;
        }
        if((action==MotionEvent.ACTION_UP||action==MotionEvent.ACTION_POINTER_UP)&&id==ringPointer){
            if(!stripRing&&!stripMoved&&stripTapOffset!=0)stripSelect(stripBase+stripTapOffset);
            ringPointer=-1;return true;
        }
        if(action==MotionEvent.ACTION_UP||action==MotionEvent.ACTION_POINTER_UP){Control c=fingers.get(id);if(c!=null){host.integratedMenuButton(c.mask,false);release(c);fingers.remove(id);invalidate();return true;}}
        if(action==MotionEvent.ACTION_CANCEL){ringPointer=-1;cancelInputs();layoutControls();return true;}
        return fingers.size()>0;
    }
}
