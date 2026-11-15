// One frame of the MPC Sample control surface. Parsing does not touch the device.
#pragma once
#include <stdint.h>

enum {
    IN_SAMPLE, IN_SEQ, IN_PAD_FX, IN_KNOB_FX, IN_SHIFT, IN_PAD_BANK, IN_ERASE, IN_NOTE_REPEAT,
    IN_B1, IN_B2, IN_B3, IN_CHOP, IN_MUTE, IN_LOOP, IN_LEVELS, IN_SAMPLE_SELECT, IN_TAP_TEMPO,
    IN_ENCODER, IN_MINUS, IN_PLUS, IN_SAMPLE_REC, IN_SEQ_REC, IN_STOP, IN_PLAY, IN_N
};

extern const unsigned char INPUT_BUTTON_NOTE[IN_N];
extern const unsigned char INPUT_PAD_NOTE[16];

// Held positions. Edges for a single frame live on struct input.
struct input_dev {
    int shift;
    unsigned held; // every button that is down, including ones pressed on earlier frames
    int knob[3];
    int fader, main;
    int pad_down[16];
    int pad_vel[16];
    int pad_at[16];
    int pad_threshold; // minimum velocity to trigger pad (0 = default 12)
    int knob_deadband; // minimum delta to trigger knob/main/fader moved (0 = default 2)
    int knob_init[3];  // 1 once initial position has been established
    int fader_init;    // 1 once initial position has been established
    int main_init;     // 1 once initial position has been established
    int midi_note_down[128];
    int midi_cc[128];
};

struct input {
    int encoder;       // signed steps this frame
    int encoder_press; // encoder pushed this frame
    int shift;         // held
    unsigned held;     // buttons down now; bit (1u << IN_*) 
    unsigned down;     // bit per button, press edge
    unsigned up;
    int knob_moved[3];
    int knob[3];       // absolute 0..127 when knob_moved
    int knob_pos[3];
    int knob_delta[3]; // relative signed steps from UI buttons, mouse wheel/drag on K1..K3
    int fader_moved, fader, fader_pos;
    int main_moved, main, main_pos;
    int pad_hit[16];      // velocity, or -1
    int pad_pressure[16]; // 0..127, or -1
    int pad_release[16];
    int pad_down[16];
    int pad_vel[16];
    int pad_at[16];

    // External chromatic MIDI keyboard / controller events (0..127)
    int midi_note_on[128];   // velocity 1..127 on note-on edge this frame, or -1
    int midi_note_off[128];  // 1 on note-off edge this frame
    int midi_note_down[128]; // 1 while key is held
    int midi_cc_moved[128];  // 1 when CC changed this frame
    int midi_cc[128];        // 0..127 CC value

    // Desktop mouse & keyboard events (in 320x240 logical screen space; mouse_y >= 240 is dock)
    int mouse_x, mouse_y;
    int mouse_down;          // 1 on left-button press edge
    int mouse_up;            // 1 on left-button release edge
    int mouse_held;          // 1 while left-button held
    int mouse_rdown;         // 1 on right-button press edge
    int mouse_wheel;         // signed scroll steps at cursor

    // Desktop keyboard text input for ui_text_editor
    char text_input[16];     // ASCII characters typed this frame
    int key_backspace;       // 1 on Backspace press
    int key_return;          // 1 on Return/Enter press
    int key_escape;          // 1 on Escape press
};

static inline int ui_mouse_in_rect(const struct input *in, int x, int y, int w, int h) {
    if (!in) return 0;
    return in->mouse_x >= x && in->mouse_x < x + w &&
           in->mouse_y >= y && in->mouse_y < y + h;
}

struct parser {
    unsigned char msg[3];
    int n, sysex;
};

void input_begin(struct input *f, const struct input_dev *d);
void input_push(struct input_dev *d, struct input *f, const unsigned char m[3]);
int input_down(const struct input *f, int button);
void input_set_pad_threshold(struct input_dev *d, int threshold);
void input_set_pot_deadband(struct input_dev *d, int deadband);

// 1 when msg holds a channel message. SysEx and realtime bytes are skipped.
int parser_feed(struct parser *p, unsigned char c);
