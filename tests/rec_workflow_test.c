/* SPDX-License-Identifier: GPL-3.0-only */
/* Copyright (C) 2026 Juan Ignacio Antonucci (Juan Jiant) */
#define UI_TEST_NO_MAIN 1
#include "ui_test.c"

int main(void)
{
    int bad = 0;
    uint32_t before, after, other;
    char label[12];
    ui_power_on();
    song.sel = 0;
    my_steps(&trk[0]); my_steps(&trk[1]);
    before = steps_sig(&trk[0]); other = steps_sig(&trk[1]);
    press(B_REC);
    bad += check("arming REC captures the music before the take", undo_ok && song.rec == 1);
    trk[0].step[0].note[0] = 77; after = steps_sig(&trk[0]);
    ly_white(B_GLO, GLO_UNDO);
    bad += check("GLO+G4 restores the take (V10.9.47: REC+A3 gone); the key is not recorded and REC disarms",
                 steps_sig(&trk[0]) == before && steps_sig(&trk[1]) == other && !song.rec && !gates());
    ly_white(B_GLO, GLO_UNDO);
    bad += check("GLO+G4 again redoes the same take", steps_sig(&trk[0]) == after && !song.rec);

    ui_power_on(); undo_ok = 0;
    ly_white(B_GLO, GLO_UNDO);
    bad += check("empty undo reports NOTHING TO UNDO and never arms REC", msg_is("NOTHING TO UNDO") && !song.rec);
    undo_mark(); trk[0].step[0].note[0] = 70; after = steps_sig(&trk[0]);
    chain.running = 1;
    ly_white(B_GLO, GLO_UNDO);
    bad += check("song-chain guard refuses undo without changing notes", msg_is("SONG PLAYS: STOP IT TO EDIT") && steps_sig(&trk[0]) == after);
    chain.running = 0;

    ui_power_on(); song.sel = 2;
    trk[2].p[P_HRQ] = 127; trk[1].p[P_HRQ] = 64;
    rec_down(); frames(512);
    turn(EN_K2, -8);
    bad += check("REC+K2 exposes partial recording quantization", trk[2].p[P_HRQ] > 0 && trk[2].p[P_HRQ] < 127);
    turn(EN_K2, -1000);
    bad += check("REC+K2 reaches fully unquantized recording", !trk[2].p[P_HRQ] && !song.rec);
    bad += check("REC map (V10.9.47): + A .. + D, C4 UNDO, D4 CLEAR (the song's)",
                 (ly_keyname(LAYER_REC, 0, 1, label), str_eq(label,"+ B")) &&
                 (ly_keyname(LAYER_REC, 0, 4, label), str_eq(label,"UNDO")) &&
                 (ly_keyname(LAYER_REC, 0, 5, label), str_eq(label,"CLEAR")));
    rec_up();

    ui_power_on(); my_steps(&trk[0]); before=steps_sig(&trk[0]); press(B_REC);
    trk[0].step[0].note[0]=78; frames(400); press(B_REC);
    ly_white(B_GLO,GLO_UNDO);
    bad += check("disarming REC keeps the original pre-take undo snapshot", steps_sig(&trk[0])==before);
    ui_power_on(); go_page(GR_ROLL); cursor_set(3); frame();
    press(B_REC);
    bad += check("REC arms stopped step entry without issuing PLAY",song.rec==1 && !song.playing && !transport_req && !seq_counting());
    {uint32_t pg=ui.page;turn(EN_SELECT,1);
     bad += check("SELECT changes SEQ page while REC is armed, keeping the step cursor",ui.page!=pg && ui.cursor==3 && song.rec==1 && !song.playing);
     turn(EN_SELECT,-1);turn(EN_PRESET,2);
     bad += check("PRESET keeps horizontal SEQ movement while REC is armed",ui.page==pg && ui.cursor==5 && !song.playing);
     key_down(7);frame();key_up(7);frame();
     bad += check("stopped REC inserts a note and advances without starting the sequencer",TSEL->step[5].n==1 && ui.cursor==6 && !song.playing && !transport_req);
    }
    press(B_PLAY);
    bad += check("PLAY independently starts an already armed recording",transport_req==1 && song.rec==1);
    song.playing=1;transport_req=0;frames(400);press(B_REC);
    bad += check("REC disarms during playback without stopping PLAY",song.rec==0 && song.playing && !transport_req);
    /* (V10.8.21: GLO > G.COMP gone) */
    bad += test_rec();
    bad += test_rec_layer();
    bad += test_rec_combos();
    {   /* (V10.8.54) GLO + A4: RESOUND, the notes kept, new sounds; GLO + G4 the sounds back */
        uint32_t e0, p0, sig;
        ui_power_on(); song.sel = 0;
        my_steps(&trk[0]); sig = steps_sig(&trk[0]);
        e0 = trk[0].eng_req; p0 = trk[0].preset;
        ly_white(B_GLO, GLO_RESOUND);
        bad += check("GLO+A4 RESOUND: the notes kept, another sound, its banner",
                     steps_sig(&trk[0]) == sig && (trk[0].eng_req != e0 || trk[0].preset != p0) && !strncmp(ui.msg, "RESOUND #", 9));
        ly_white(B_GLO, GLO_UNDO);
        bad += check("GLO+G4 after RESOUND: the sound back", trk[0].eng_req == e0 && trk[0].preset == p0 && steps_sig(&trk[0]) == sig);
    }
    return bad != 0;
}

