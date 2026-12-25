#include "show.h"

#include <string.h>

static PcShowBuffer *buffer_at(PcShow *s, unsigned x, unsigned y) {
    for (int i = 0; i < 2; i++) {
        if (s->buffer[i].known && s->buffer[i].x == x && s->buffer[i].y == y) return &s->buffer[i];
    }
    return NULL;
}

/* `pass` is in the buffer at x, y from now on; not `known`: something else is */
static void keep(PcShow *s, unsigned x, unsigned y, unsigned pass, bool known) {
    PcShowBuffer *b = buffer_at(s, x, y);

    if (!b && !known) return;
    if (!b) b = !s->buffer[0].known ? &s->buffer[0] : !s->buffer[1].known ? &s->buffer[1] :
                &s->buffer[s->buffer[0].pass > s->buffer[1].pass];     /* a third place: the older one goes */
    *b = (PcShowBuffer){x, y, pass, known};
}

void pc_show_top(PcShow *s, unsigned pass, PcShowArea draws, PcInterpReason verdict, bool on) {
    s->pass = pass;
    s->x = draws.x;
    s->y = draws.y;
    s->plain = draws.plain;
    s->verdict = verdict;
    s->on = on;
    s->waiting = true;
    s->flipped = false;
    s->seeds = 0;
}

/* The presents since the last walk are the time the pair takes. 2 to 4: rows 1 and 5 of pace.h's table are not blended. */
static PcInterpReason judge(const PcShow *s) {
    if (!s->on || !s->pace.anchored) return PC_INTERP_FIRST;
    if (s->gap) return PC_INTERP_RESET;
    if (s->verdict != PC_INTERP_OK) return s->verdict;
    if (s->pace.elapsed < 2 || s->pace.elapsed > 4) return PC_INTERP_INTERVAL;
    return s->plain ? PC_INTERP_OK : PC_INTERP_RESET;
}

unsigned pc_show_flip(PcShow *s, unsigned x, unsigned y) {
    if (!s->waiting) {
        /* nobody but the frame loop turns the display; if somebody does, only its own display is right */
        pc_pace_reset(&s->pace, true);
        s->lead = false;
        return 0;
    }
    s->flipped = true;
    s->seeds = 0;
    /* the display turns away from the buffer this pass draws in */
    if (judge(s) == PC_INTERP_OK && !(x == s->x && y == s->y)) s->seeds = (unsigned)s->pace.elapsed - 1;
    return s->seeds;
}

PcInterpReason pc_show_walk(PcShow *s, bool walked, const PcShowDraw *draw) {
    PcInterpReason reason = judge(s);
    unsigned interval = s->pace.elapsed > 0 ? (unsigned)s->pace.elapsed : 1;

    s->waiting = false;
    keep(s, s->x, s->y, s->pass, walked && s->plain);
    if (!walked) {
        /* the buffer is cleared and stays empty: what the game shows is right */
        pc_pace_reset(&s->pace, true);
        s->gap = false;
        return PC_INTERP_SKIP_OTAG;
    }
    if (reason == PC_INTERP_OK) {
        unsigned step = 1;

        if (!s->flipped) reason = PC_INTERP_SKIP_ENV;
        else if (s->seeds != interval - 1) reason = PC_INTERP_RESET;
        else {
            while (step < interval && draw->replay(draw->user, (double)step / interval)) step++;
            if (step < interval) reason = PC_INTERP_RESET;
        }
    }
    if (s->gap || s->pace.elapsed == 0) pc_pace_reset(&s->pace, false);
    s->gap = false;
    if (pc_pace_walk(&s->pace, s->pass, interval, reason, s->flipped) != PC_PACE_OK) {
        s->refused++;
        pc_pace_reset(&s->pace, true);
        reason = PC_INTERP_RESET;
    }
    return reason;
}

void pc_show_missed(PcShow *s) {
    s->gap = true;
}

static void finished(PcShowPicture *out, const PcShowBuffer *b, PcPacePicture as) {
    out->frame.picture = as;
    out->step = 0;
    out->x = b->x;
    out->y = b->y;
    out->known = true;
    out->from = out->to = b->pass;
}

void pc_show_present(PcShow *s, PcShowArea display, const PcShowDraw *draw, PcShowPicture *out) {
    const PcShowBuffer *shown = display.plain ? buffer_at(s, display.x, display.y) : NULL;
    const PcShowBuffer *walked = NULL;      /* the last pass drawn, in its buffer */

    memset(out, 0, sizeof(*out));
    if (pc_pace_present(&s->pace, &out->frame) != PC_PACE_OK) s->refused++;
    out->x = display.x;
    out->y = display.y;
    PcPacePicture wish = out->frame.picture;
    out->frame.picture = PC_PACE_DISPLAY;
    if (shown) {
        out->known = true;
        out->from = out->to = shown->pass;
    }
    if (!display.plain) {
        if (wish == PC_PACE_BLEND || wish == PC_PACE_FULL) out->instead = "display";
        s->lead = false;
        s->whole = 0;
        return;
    }
    for (int i = 0; i < 2; i++) {
        if (s->buffer[i].known && s->buffer[i].pass == s->pace.pass) walked = &s->buffer[i];
    }
    /* a pass that was shown finished, for a picture that was not ready, is not taken back for a later step */
    if (wish == PC_PACE_BLEND && walked && s->whole != s->pace.pass && draw->ready(draw->user, out->frame.step)) {
        out->frame.picture = PC_PACE_BLEND;
        out->step = out->frame.step;
        out->x = walked->x;
        out->y = walked->y;
        out->known = true;
        out->from = s->pace.pass - 1;
        out->to = s->pace.pass;
    } else if ((wish == PC_PACE_BLEND || wish == PC_PACE_FULL) && walked) {
        if (wish == PC_PACE_BLEND) out->instead = s->whole == s->pace.pass ? "finished" : "not-ready";
        finished(out, walked, PC_PACE_FULL);
    } else if (wish == PC_PACE_BLEND || wish == PC_PACE_FULL) {
        out->instead = "no-buffer";
    }
    if (out->frame.picture == PC_PACE_DISPLAY && s->lead && shown && shown->pass < s->newest) {
        /* the game's own display is still at a pass older than what was shown */
        for (int i = 0; i < 2; i++) {
            if (s->buffer[i].known && s->buffer[i].pass == s->newest) finished(out, &s->buffer[i], PC_PACE_HOLD);
        }
    }
    s->lead = out->frame.picture != PC_PACE_DISPLAY;
    if (s->lead) s->newest = out->to;
    s->whole = out->known && out->from == out->to ? out->to : 0;
}
