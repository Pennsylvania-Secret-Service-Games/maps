

#include <raylib.h>
#include <stdio.h>
#define BRIDGET_UI_IMPL
#include "utils.h"
int main(void) {
    InitWindow(1000, 1000, "hello window");
    UI ui;
    bool show_second_text = false;
    int count = 0;
    string last_input = "";
    Texture icon = LoadTexture("test_icon.png");
    while (!WindowShouldClose()) {
        {
            ui.begin_frame();
            ui.begin_panel(100, 100, 800);
            ui.text("hello window!");
            if (!show_second_text) {
                if (ui.text_button("show second text")) {
                    show_second_text = true;
                }
            } else {
                if (ui.text_button("hide second text")) {
                    show_second_text = false;
                }
                ui.text("second text!");
            }
            ui.begin_panel_horizontal(0, 0, 600);
            ui.text("testing 1 2 3");
            if (ui.icon_button(&icon)) {
                count += 1;
                count = clamp(count, 0, 100);
            }
            if (ui.icon_button(&icon)) {
                count -= 1;
                count = clamp(count, 0, 100);
            }
            ui.text("gay 2");
            ui.end_panel_horizontal();
            ui.begin_scrollbox(0, 0, 100, 100, "scrollbox0");
            for (int i = 0; i < count; i++) {
                if (ui.text_button(string_format("reset %d\n", i))) {
                    count = i;
                    break;
                }
            }
            ui.end_scrollbox();
            string txt;
            if (ui.text_input(txt, 100, true, "txt", 500)) {
                last_input = txt;
            }
            ui.text(string_format("last input:%s", last_input.c_str()));
            ui.end_panel();
            ui.end_frame();
        }
        ui.update();
        BeginDrawing();
        ClearBackground(WHITE);
        ui.draw();
        EndDrawing();
    }
}
