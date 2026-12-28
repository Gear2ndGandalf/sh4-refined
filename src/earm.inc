// ================================================================ v3.98.0 ARM: her reaching hand in Room 302, and the door that waits for it
// Bit 16 of the hand-over with Playable Eileen (v1.45.0 and later): she leaves four sites stock and her own hand rests; ours is the same hand on
// the body SH4 Refined already draws (ebody.inc). Pure part: earm_sim.h. Spec: SH4PlayableEileen\staging\s88_remake\k2\STEP2_SPEC.md.
//   0x4F7452  mov eax, [0xFD5C3C]   the pending exit of the request pass 0x4F7370; [0xFD5C3C] lives one frame, so a waiting door's exit is kept
//                                   here and handed back every frame
//   0x4F745B  call 0x4F72F0         starts the room change: 1 while a door waits (as in the frame of a started change), then the stock call
//   0x4F72D0  mov eax, [0xFD5AA0]   "is a room change pending?": 1 while a door waits, or an event would start under the closed door
//   0x4FFF21  call 0x4FFD60         "is the view turned onto the thing?" (edi = its angles): 0 while the event of a thing that takes the view waits
// All four or none. While a door waits the player lock [0x10A1914] is set, only if it was 0, and given back only if we set it (her curse's fall
// waits for that lock). With Henry played, without her body, or without the bit, all four answer as the game does.
// Every end of her body ends a wait (ebody.inc g_ebArmEnd): the switch Off, another outfit, the room left, the row Off, a fault.
// v3.100.0 HENRY: his hand too, by his own row ([Room302] HenryReach, Off by default): the same machine with his numbers (earm_sim.h kEaBody), on his
// body (hbody.inc g_hyArmTick / End / Draw). The four sites have one owner a session: with Playable Eileen loaded they are ours only when she gives
// bit 16 (then for both), else his hand stays off and its row is grey; without her they are taken once, when his row is On and his body's own sites
// are in (EaHisLook). With his row Off nothing is patched for him, and with her sites in ours all four answer as the game does.

static EaArm g_eaArm;
static EaHold g_eaHold;
static EaModel g_eaModel;
static const BYTE *g_eaModelOf;       // the model g_eaModel was made from
static int g_eaTaken, g_eaFault, g_eaSaid;
static volatile DWORD g_eaPending;    // 1 while a door waits (read by EaPendingStub)
static float g_eaSpeed;               // her smoothed ground speed, units a tick
static long g_eaBody;                 // the body it belongs to
static int g_eaWho = HY_WHO_EILEEN;   // v3.100.0 HENRY: whose hand it was last (the log's name after the body is gone)
static int g_eaHisTried;              // ... the four sites were tried for him (once a session)
static int g_eaHisSaid;               // ... why his hand cannot be was logged
static const char *const kEaName[2] = { "henry's hand", "eileen's hand" };
static volatile LONG g_eaLogs, g_eaFaultLogs;
#define EA_LOCK (*(volatile DWORD *)0x10A1914)
#define EA_EXIT (*(volatile DWORD *)0xFD5C3C)

#ifndef EA_NOW
static double EaClock(void)
{
    static LARGE_INTEGER f;
    LARGE_INTEGER c;
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart / (double)f.QuadPart;
}
#define EA_NOW EaClock()
#endif
static int EaPtr(DWORD p) { return (p & 0x4FFFFFFF) != 0; }  // (the lists' own end marks)
// v3.100.0 HENRY: whose body is built; his row and his fixed near share and delay (her defaults), her three rows
static int EaHis(void) { return g_hy.who == HY_WHO_HENRY; }
static int EaOn(void) { return EaHis() ? g_hyIdx[HYK_HAND] == 1 : EyVal(EYK_ARM) != 0.0f; }
static float EaNear(void) { return EaHis() ? 0.35f : EyVal(EYK_ARMNEAR); }
static float EaDelay(void) { return EaHis() ? 0.5f : EyVal(EYK_ARMDELAY); }
static long EaSerial(void) { return EaHis() ? -1 : g_ebSerial; }  // (every end of his body clears the arm: EaBodyEnd)
static int EaHisOut(void) { return EaHis() && g_eaTaken && !g_eaFault && EaOn() && (g_eaArm.phase || g_eaArm.w > 0.001f); }  // (the draw's own rule; hbody.inc HyNearSet)
static int EaStands(void) { return g_eaTaken && !g_eaFault && g_hy.built && HY_STAGE == 1; }
static int EaMayWait(void) { return EaStands() && EaOn() && EaDelay() > 0.0f && !g_hy.hidden; }  // rule 4

// ---------------------------------------------------------------- the ends of a wait
static void EaHoldEnd(const char *why)
{
    EaHold *const h = &g_eaHold;
    if (h->locked && EA_LOCK == 1) EA_LOCK = 0;  // rule 2
    if (LogQuota(&g_eaLogs, 200))
        Log("%s: %s after %.2f s (%s, hand %.2f)", kEaName[g_eaWho], h->kind == EAH_DOOR ? "the door is handed to the game" : "the event may start",
            (double)h->held, why, (double)EaEased(g_eaArm.w));
    if (h->kind == EAH_THING) h->doneObj = h->obj;
    h->kind = EAH_NONE, h->locked = 0;
    g_eaPending = 0;
}
// Her body ends (rule 3). go = within her tick (another outfit, Show Body Off, a lost part) or by a fault: a door she has pressed goes in this very
// frame (the request pass comes after her tick). The switch Off and a room left: the press is forgotten, as in Playable Eileen's own Off.
static void EaBodyEnd(int go)
{
    EaHold *const h = &g_eaHold;
    if (h->kind == EAH_DOOR && go && HY_STAGE == 1) h->go = h->exit, h->goRoom = *(const DWORD *)0xFD5A94, h->goT = EA_NOW;
    if (h->kind) EaHoldEnd(go ? "another body" : g_eaWho == HY_WHO_HENRY ? "his body is gone" : "her body is gone");
    memset(&g_eaArm, 0, sizeof g_eaArm);
    g_eaModelOf = NULL, g_eaBody = 0, g_eaSpeed = 0.0f;
}
static void EaFaulted(const char *where)
{
    g_eaFault = 1;
    __try {
        if (g_eaHold.kind == EAH_DOOR) EA_EXIT = g_eaHold.exit;  // (a door is never lost: rule 1)
        if (g_eaHold.kind) EaHoldEnd("a fault");
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    g_eaHold.kind = EAH_NONE, g_eaPending = 0;
    if (LogQuota(&g_eaFaultLogs, 3)) LogAnomaly("room 302", "%s: %s faulted: no reaching hand and no waiting door this session", kEaName[g_eaWho], where);
}

// ---------------------------------------------------------------- what the game says
static const BYTE *EaExits(int *count)  // the exits of the current room: u8 count, then 0x38 bytes each
{
    const DWORD st = *(const DWORD *)(0x62FFFC + 4), room = *(const DWORD *)0xFD5A94;
    const BYTE *rp;
    *count = 0;
    if (!st || !room || room > *(const DWORD *)st) return NULL;
    rp = *(const BYTE *const *)(st + 0xC + 4 * room);
    if (!rp) return NULL;
    *count = rp[0];
    return rp + 4;
}
static void EaDoorOf(const BYTE *e, EaDoor *d)
{
    d->at = (unsigned)(ULONG_PTR)e, d->id = e[0xC];
    d->ax = *(const float *)e, d->az = *(const float *)(e + 8), d->bx = *(const float *)(e + 0x10), d->bz = *(const float *)(e + 0x18);
}
static const BYTE *EaPointOf(const BYTE *obj)  // an event object's point record, when it has one
{
    const BYTE *const desc = obj ? *(const BYTE *const *)(obj + 0x41C) : NULL;
    return desc && (desc[0xC] & 1) ? desc : NULL;
}
static unsigned EaLook(float *pt, int *kind)  // the thing looked at, when it is a live event object of this room
{
    const BYTE *const obj = *(const BYTE *const *)0x13D7B08, *node, *desc;
    int i;
    if (!obj) return 0;
    node = *(const BYTE *const *)0x13D8200;
    for (i = 0; node && i < 1024 && *(const BYTE *const *)(node + 4) != obj; ++i) node = *(const BYTE *const *)(node + 0xC);
    if (!node || i >= 1024 || !(desc = EaPointOf(obj))) return 0;
    memcpy(pt, desc + 0x30, 12);
    *kind = *(const WORD *)(desc + 6);
    return EaFin3(pt) ? (unsigned)(ULONG_PTR)obj : 0;
}
static int EaEvents(EaEvent *ev)  // the running events that an object started, newest first
{
    const BYTE *node = (const BYTE *)0xFD198C;
    int i, n = 0;
    for (i = 0; i < EA_EVENTS; ++i) {
        const DWORD next = *(const DWORD *)(node + 4);
        const BYTE *inst, *obj, *desc, *zone;
        DWORD trig;
        if (!EaPtr(next)) break;
        node = (const BYTE *)(ULONG_PTR)next;
        inst = *(const BYTE *const *)(node + 8);
        if (!EaPtr((DWORD)(ULONG_PTR)inst)) continue;
        trig = *(const DWORD *)(inst + 0x5C);
        if (!EaPtr(trig)) continue;
        obj = *(const BYTE *const *)(ULONG_PTR)(trig + 4), desc = EaPointOf(obj), zone = obj ? *(const BYTE *const *)(obj + 0x424) : NULL;
        memset(&ev[n], 0, sizeof ev[n]);
        ev[n].inst = (unsigned)(ULONG_PTR)inst, ev[n].obj = (unsigned)(ULONG_PTR)obj;
        if (desc) ev[n].hasPt = 1, memcpy(ev[n].pt, desc + 0x30, 12);
        if (zone) {  // +0x10 shape, +0x14 flags: 4 = the action button; shapes 4, 5, 6 are the look-at list's and the doors'
            const DWORD shape = *(const DWORD *)(zone + 0x10);
            ev[n].button = (*(const DWORD *)(zone + 0x14) & 4) != 0 && shape != 4 && shape != 5 && shape != 6;
        }
        ++n;
    }
    return n;
}
static void EaStand(float *fx, float *fz, float *pos)  // where she stands and faces: the model object's own root
{
    const float *const q = (const float *)HY_OBJ;
    const float x = 2.0f * (q[0] * q[2] + q[3] * q[1]), z = 1.0f - 2.0f * (q[0] * q[0] + q[1] * q[1]), n = sqrtf(x * x + z * z);
    *fx = g_hy.fx, *fz = g_hy.fz;
    if (HyFinite(n) && n > 1e-4f) *fx = x / n, *fz = z / n;
    memcpy(pos, q + 4, 12);
}
static int EaDoorOpens(const BYTE *e)  // will the room change start? only then a door waits: a door that refuses says so at once
{
    const DWORD st = *(const DWORD *)(0x62FFFC + 4);
    const int door = e[0xC], here = e[0xD];
    const BYTE *pr;
    DWORD cbt, cb;
    int dest;
    if (!st || door < 1 || (DWORD)door > *(const DWORD *)(st + 4) || !*(const DWORD *)(st + 8)) return 0;
    pr = *(const BYTE *const *)(st + 8) + 2 * (door - 1);
    dest = pr[0] == here ? pr[1] : pr[1] == here ? pr[0] : -1;
    if (dest <= 0) return 0;
    cbt = *(const DWORD *)(st + 0xC), cb = cbt ? *(const DWORD *)(cbt + 4 * (door - 1)) : 0;
    if (!cb) return 1;
    if (cb == 0x44BDD0 || cb == 0x4FCFA0 || cb == 0x4FD010) return ((Fn2)(ULONG_PTR)cb)(here, dest) != -1;  // (these only read)
    if (cb == 0x4FCFD0) return *(const BYTE *)0x13D815C & 1;  // (asking it would queue its message)
    return 0;
}

// ---------------------------------------------------------------- the tick (the end of her afterUpdate, ebody.inc) and the draw
static void EaTickDo(void)
{
    static EaDoor door[EA_DOORS];
    static EaEvent ev[EA_EVENTS];
    EaIn in;
    const BYTE *e;
    float dx, dz, d;
    int i, n, said;
    memset(&in, 0, sizeof in);
    g_eaWho = EaHis() ? HY_WHO_HENRY : HY_WHO_EILEEN, in.bd = &kEaBody[g_eaWho];  // v3.100.0 HENRY
    if (g_eaBody != EaSerial()) g_eaBody = EaSerial(), g_eaSpeed = 0.0f;
    dx = *(const float *)(HY_P + 0x40) - *(const float *)(HY_P + 0x70), dz = *(const float *)(HY_P + 0x48) - *(const float *)(HY_P + 0x78);
    d = sqrtf(dx * dx + dz * dz);
    g_eaSpeed = 0.5f * (g_eaSpeed + (HyFinite(d) && d <= 60.0f ? d : 0.0f));  // (a teleport is no step)
    in.now = EA_NOW, in.on = EaOn(), in.nearShare = EaNear();
    in.body = EaSerial(), in.room = *(const DWORD *)0xFD5A94;
    in.k30 = HyRateK(*(volatile const int *)0x5D5248), in.speed = g_eaSpeed;
    in.latch = *(volatile const DWORD *)0x13D7B14 == 1 || *(volatile const DWORD *)0x13D7B18 == 1;
    if (in.on) {
        in.look = EaLook(in.lookPt, &in.lookKind);
        in.px = *(const float *)(HY_P + 0x40), in.pz = *(const float *)(HY_P + 0x48);
        EaStand(&in.fx, &in.fz, in.pos);
        memcpy(in.eye, HY_DRAWN + 12, 12);
        e = EaExits(&n);
        for (i = 0; i < n && i < EA_DOORS; ++i) EaDoorOf(e + 0x38 * i, &door[i]);
        in.door = door, in.doors = i;
        in.ev = ev, in.evs = EaEvents(ev);
        // the press on a thing was given up: its wait ends; the thing just let go passes until its press is over
        if (g_eaHold.kind == EAH_THING && !in.latch) EaHoldEnd("the press was given up");
        if (!in.latch) g_eaHold.doneObj = 0;
    } else if (g_eaHold.kind == EAH_THING) {
        EaHoldEnd(EaHis() ? "Henry's Hand Off" : "Arm Reach Off");
    }
    said = EaTickSim(&g_eaArm, &in);
    if ((said & (EA_SAID_PRESS | EA_SAID_BUTTON)) && LogQuota(&g_eaLogs, 200))
        Log("%s: out to %s at (%.0f, %.0f, %.0f) in room %u", kEaName[g_eaWho], said & EA_SAID_BUTTON ? "what the button started" : "the thing pressed",
            (double)g_eaArm.pt[0], (double)g_eaArm.pt[1], (double)g_eaArm.pt[2], in.room);
}
static void EaTick(void)
{
    if (!EaStands()) return;
    if (EaHis() && !EaOn() && !g_eaHold.kind && !g_eaArm.phase && g_eaArm.w == 0.0f) return;  // v3.100.0 HENRY: Off and at rest: not even a look
    __try {
        EaTickDo();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        EaFaulted("the tick");
    }
}
static void EaDraw(const BYTE *mdl, float *mats)  // on the final matrices of a draw, after the shift, the held arms and the head fold
{
    if (g_eaFault || g_hy.hidden || !(g_eaArm.w > 0.001f) || !EaOn()) return;
    __try {
        float fx, fz, pos[3];
        EaSolved sv;
        if (g_eaModelOf != mdl) {
            const DWORD n = *(const DWORD *)(mdl + 0xC), po = *(const DWORD *)(mdl + 0x10), bo = *(const DWORD *)(mdl + 8);
            g_eaModelOf = mdl, g_eaModel.ok = 0;
            if (*(const DWORD *)mdl == 0xFFFF0003u && n >= 17 && n <= 128 && po && bo && !EaModelMake(&g_eaModel, mdl + po, n, (const float *)(mdl + bo + 16 * 64)) &&
                LogQuota(&g_eaLogs, 200))
                Log("%s: this body has no right arm chain 12 to 16: no reach", kEaName[g_eaWho]);
        }
        EaStand(&fx, &fz, pos);
        if (EaSolve(&g_eaModel, mats, g_eaArm.tgt, EaEased(g_eaArm.w), fx, fz, g_eaArm.palmSet ? g_eaArm.palm : NULL, kEaBody[EaHis() ? HY_WHO_HENRY : HY_WHO_EILEEN].palm, &sv) &&
            !g_eaArm.drawnSaid && g_eaArm.phase && g_eaArm.w > 0.95f) {
            g_eaArm.drawnSaid = 1;
            if (LogQuota(&g_eaLogs, 200))
                Log("%s: drawn at full reach: wrist %.1f from its goal, elbow %.0f deg, hand turned %.0f deg, goal %.0f from the point", kEaName[g_eaWho],
                    (double)sv.wristErr, (double)sv.elbowDeg, (double)sv.twistDeg, (double)sv.goalGap);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        EaFaulted("the draw");
    }
}

// ---------------------------------------------------------------- the four sites
static DWORD EaExitReadDo(void)
{
    const DWORD req = EA_EXIT;
    EaHold *const h = &g_eaHold;
    if (h->go) {
        const DWORD go = h->go;
        if (!req && h->goRoom == *(const DWORD *)0xFD5A94 && HY_STAGE == 1 && EA_NOW - h->goT < 0.1) return go;  // (EaGateDo clears it)
        h->go = 0;
    }
    if (h->kind != EAH_DOOR) return req;
    if (req && req != h->exit) {  // (cannot be while the lock is set; the game's own press wins)
        EaHoldEnd("another door");
        return req;
    }
    return h->exit;
}
static DWORD __cdecl EaExitRead(void)
{
    __try {
        return EaExitReadDo();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        EaFaulted("the exit read");
        return EA_EXIT;
    }
}
static __declspec(naked) void EaExitStub(void)  // 0x4F7452 (was mov eax, [0xFD5C3C])
{
    __asm {
        push ecx
        push edx
        call EaExitRead
        pop edx
        pop ecx
        ret
    }
}
static int EaGateDo(void)  // 1 = the door waits; 0 = the stock call (with [0xFD5C3C] as it must be)
{
    EaHold *const h = &g_eaHold;
    const double now = EA_NOW;
    DWORD req;
    const BYTE *e;
    EaDoor d;
    float fx, fz, pos[3];
    int i, n;
    if (h->go) {
        if (!EA_EXIT) EA_EXIT = h->go;
        h->go = 0;
        return 0;
    }
    if (h->kind == EAH_DOOR) {
        const int may = EaMayWait();
        if (may && !EaHoldStep(h, EaEased(g_eaArm.w), now, EaDelay())) return 1;
        req = h->exit;
        EaHoldEnd(!may ? EaHis() ? "his body is not shown, or his hand is Off" : "her body is not shown, or no wait is set" : h->full >= EA_DWELL ? "the hand is out" : EaHis() ? "the time is over" : "Arm Reach Delay is over");
        EA_EXIT = req;  // rule 7
        return 0;
    }
    req = EA_EXIT;
    if (!req || EaPressAgain(h, req, now) || !EaStands() || !EaOn()) return 0;
    h->lastExit = req, h->lastExitT = now;
    e = EaExits(&n);
    for (i = 0; i < n && (DWORD)(ULONG_PTR)(e + 0x38 * i) != req; ++i) {}
    if (i >= n) return 0;
    e += 0x38 * i;
    EaDoorOf(e, &d);
    EaStand(&fx, &fz, pos);
    g_eaWho = EaHis() ? HY_WHO_HENRY : HY_WHO_EILEEN;  // v3.100.0 HENRY
    EaPressDoor(&g_eaArm, &kEaBody[g_eaWho], &d, fx, fz, pos, HY_DRAWN + 12, now);  // the hand goes out in this frame, waiting or not
    n = EaMayWait() && EaDoorOpens(e);
    if (LogQuota(&g_eaLogs, 200))
        Log("%s: door %02d pressed: %s", kEaName[g_eaWho], d.id, n ? g_eaWho == HY_WHO_HENRY ? "it waits for his hand" : "it waits for her hand" : EaMayWait() ? "it does not open now: the game answers at once" : "no wait");
    if (!n) return 0;
    EaHoldStart(h, EAH_DOOR, req, now);
    h->locked = EA_LOCK == 0;
    if (h->locked) EA_LOCK = 1;
    g_eaPending = 1;
    return 1;
}
static int __cdecl EaGate(void)  // 0x4F745B (was call 0x4F72F0)
{
    int wait = 0;
    __try {
        wait = EaGateDo();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        EaFaulted("the door");
    }
    return wait ? 1 : ((Fn0)0x4F72F0)();
}
static const DWORD g_eaPendingBack = 0x4F72D5;
static __declspec(naked) void EaPendingStub(void)  // 0x4F72D0 (was mov eax, [0xFD5AA0]; a jump)
{
    __asm {
        cmp g_eaPending, 0
        jne waits
        mov eax, dword ptr ds:[0xFD5AA0]
        jmp dword ptr [g_eaPendingBack]
    waits:
        mov eax, 1
        ret
    }
}
static int EaTurnedDo(int turned)
{
    EaHold *const h = &g_eaHold;
    const BYTE *ent, *obj, *desc;
    if (turned != 1 || h->kind == EAH_DOOR || !EaMayWait()) return turned;
    ent = *(const BYTE *const *)0x13D7B00;  // the look-at entry in the middle of the view (valid inside the camera's update)
    obj = ent ? *(const BYTE *const *)(ent + 4) : NULL, desc = EaPointOf(obj);
    if (!desc || *(const WORD *)(desc + 6) != 9) return turned;  // texts, pickups: no wait
    if (h->kind == EAH_THING && h->obj == (DWORD)(ULONG_PTR)obj) {
        if (!EaHoldStep(h, EaEased(g_eaArm.w), EA_NOW, EaDelay())) return 0;
        EaHoldEnd(h->full >= EA_DWELL ? "the hand is out" : EaHis() ? "the time is over" : "Arm Reach Delay is over");
        return turned;
    }
    if ((DWORD)(ULONG_PTR)obj == h->doneObj) return turned;  // let go for this press already
    if (g_eaArm.phase != 1 || g_eaArm.obj != (DWORD)(ULONG_PTR)obj) EaPressThing(&g_eaArm, (DWORD)(ULONG_PTR)obj, (const float *)(desc + 0x30), 9, EA_NOW);
    EaHoldStart(h, EAH_THING, (DWORD)(ULONG_PTR)obj, EA_NOW);
    return 0;
}
static int __cdecl EaTurned(int turned)
{
    __try {
        return EaTurnedDo(turned);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        EaFaulted("the view test");
        return turned;
    }
}
static const DWORD g_eaTurnedStock = 0x4FFD60;
static __declspec(naked) void EaTurnedStub(void)  // 0x4FFF21 (was call 0x4FFD60; it reads edi)
{
    __asm {
        call dword ptr [g_eaTurnedStock]
        push eax
        call EaTurned
        add esp, 4
        ret
    }
}

// ---------------------------------------------------------------- who has it; the install (room302.inc R3Decide, before `decided`)
static const Site kEaSites[4] = {
    { 0x4F7452, { 0xA1, 0x3C, 0x5C, 0xFD, 0x00 }, 5 },  // mov eax, [0xFD5C3C]
    { 0x4F745B, { 0xE8, 0x90, 0xFE, 0xFF, 0xFF }, 5 },  // call 0x4F72F0
    { 0x4F72D0, { 0xA1, 0xA0, 0x5A, 0xFD, 0x00 }, 5 },  // mov eax, [0xFD5AA0]
    { 0x4FFF21, { 0xE8, 0x3A, 0xFE, 0xFF, 0xFF }, 5 },  // call 0x4FFD60
};
static LONG EaTaken(void) { return g_eaTaken ? (LONG)R3_EARM : 0; }
static int EaTablesOk(void)
{
    const void *state, *variant;
    __try {
        return EbPart("SH4PE_Room302Eileen", EB_PE_MAGIC, sizeof(EbPeState), &state) == EB_PART_OK &&
               EbPart("SH4PE_Variant", EB_VARIANT_MAGIC, 0, &variant) == EB_PART_OK;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}
// v3.100.0 HENRY: the four sites, for hers and for his. when NULL: only asks, do they hold the game's bytes? (a plain compare, no complaint);
// else the four jumps go in, all or none, and only over the game's bytes
static int EaSites(const char *when)
{
    GpPatch set[4];
    int i, stock = 1;
    for (i = 0; i < 4; ++i) stock &= !memcmp((const void *)(ULONG_PTR)kEaSites[i].va, kEaSites[i].stock, kEaSites[i].len);
    if (!when || !stock) return stock;
    GpBranch(&set[0], 0x4F7452, 0xE8, EaExitStub, 5);
    GpBranch(&set[1], 0x4F745B, 0xE8, EaGate, 5);
    GpBranch(&set[2], 0x4F72D0, 0xE9, EaPendingStub, 5);
    GpBranch(&set[3], 0x4FFF21, 0xE8, EaTurnedStub, 5);
    if (!GpApplyAll(set, 4, "room 302 reaching hand")) return 0;
    g_eaTaken = 1;
    g_ebArmTick = EaTick, g_ebArmEnd = EaBodyEnd, g_ebArmDraw = EaDraw;
    g_hyArmTick = EaTick, g_hyArmEnd = EaBodyEnd, g_hyArmDraw = EaDraw;
    Log("%s: SH4 Refined's (%s): 004F7452, 004F745B, 004F72D0, 004FFF21", kEaName[g_eaWho], when);
    return 1;
}
static void EaInstall(int atTick, const char *when)
{
    const int decided = g_r3Yield && g_r3Yield->decided;
    const unsigned yield = decided ? (unsigned)g_r3Yield->yield : 0u;
    const char *why;
    int stock;
    if (g_eaTaken) return;
    // (a plain compare, no complaint: with a Playable Eileen that keeps the hand her hooks are there, and that is right)
    stock = EaSites(NULL);  // v3.100.0 HENRY
    if (!decided) {  // not asked yet: with sites that are not the game's we do not offer it, and hers goes on
        if (!stock && !atTick) InterlockedAnd((volatile LONG *)&SH4R_Room302.offer, ~(LONG)R3_EARM);
        return;
    }
    if (!(yield & R3_EARM)) return;  // hers (or a Playable Eileen that does not know the bit)
    why = !(yield & R3_EBODY) || g_r3Yield->version < 2u ? "without her body"
        : !EaTablesOk() ? "with a table that is not in the agreed form" : !stock ? "but a site does not hold the game's bytes" : NULL;
    g_eaWho = HY_WHO_EILEEN;
    if (!why && !EaSites(when)) why = "but a site could not be written";  // v3.100.0 HENRY
    if (why) {
        if (!g_eaSaid++) LogAnomaly("room 302", "eileen's hand: Playable Eileen leaves it to SH4 Refined %s: nobody's hand this session, the game's own doors", why);
    }
}
// v3.100.0 HENRY: his hand at the end of the start and once a game tick: may it be (his row's grey), and without Playable Eileen the sites themselves,
// once his row is On and his body's own sites are in
static void EaHisLook(const char *when)
{
    const char *why = NULL;
    if (!g_eaTaken && !g_r3Pe && !g_eaHisTried && g_hyIdx[HYK_HAND] == 1 && g_hyHost == HY_HOST_NATIVE && g_hyNative) {
        g_eaHisTried = 1, g_eaWho = HY_WHO_HENRY;
        if (!EaSites(NULL)) why = "a site does not hold the game's bytes (another mod?)";
        else if (!EaSites(when)) why = "a site could not be written";
        if (why) LogAnomaly("room 302", "henry's hand: %s: no reaching hand this session, the game's own doors", why);
    }
    g_hyHandNo = g_eaFault || (!g_eaTaken && (g_eaHisTried || (g_r3Pe && g_r3Decided)));
    if (g_hyHandNo && !g_eaTaken && !why && !g_eaHisTried && g_hyIdx[HYK_HAND] == 1 && !g_eaHisSaid) {
        g_eaHisSaid = 1;
        Log("henry's hand: Playable Eileen v%lu.%lu keeps the four sites of the reaching hand (she gives them from v1.45 on, unless [Room302] HandOver=0): "
            "his hand stays off this session, the game's own doors", g_r3PeVer >> 16, g_r3PeVer & 0xFFFF);
    }
}
