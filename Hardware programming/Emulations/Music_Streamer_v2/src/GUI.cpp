#include "GUI.h"
#include "globals.h"
#include <stdio.h>
#include <raylib.h>
#include <dirent.h>
#include <string.h>

#define WINDOW_WIDTH  420
#define WINDOW_HEIGHT 240

#define REACTOR_WIDTH  100  // 50x2
#define REACTOR_HEIGHT 240

#define TFT_WIDTH 320
#define TFT_HEIGHT 240
#define TFT_FPS 60
#define TFT_VISIBLE_ITEMS 12

#define MODULE_NAME "GUI"

Font font;
// Reactor reactor_left;
// Reactor reactor_right;

MenuItem settingsMenu[] = {
    { "Brightness",         NULL, 0, NULL },
    { "Themes",             NULL, 0, NULL },
    { "Scroll Wrapping",    NULL, 0, NULL }
};

MenuItem mainMenu[] = {
    { "Songs",      NULL, 0, OpenSongs },
    { "Settings",   settingsMenu, sizeof(settingsMenu)/sizeof(settingsMenu[0]), NULL },
    { "Search",     NULL, 0, NULL }
};

UIState ui = {
    .currentMenu = mainMenu,
    .itemCount = sizeof(mainMenu)/sizeof(mainMenu[0]),
    .selected = 0,
    .scroll = 0,
    .parentIndex = 0
};

SongBrowser songBrowser;
AudioPlayerMenu audioPlayerMenu;

void RAYLIB_INIT(void){
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "TFT Display++ (emulation)");
    SetTargetFPS(TFT_FPS);
    font = LoadFontEx("./assets/Fonts/NotoSans-Medium.ttf", 16, 0, 0);
    SetTextureFilter(font.texture, TEXTURE_FILTER_POINT);
    SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
}

void RAYLIB_END(void){
    UnloadFont(font);
    CloseWindow();
}

void UIState::Enter(void){
    MenuItem *item = &currentMenu[selected];

    if(item->children){
        parentStack[parentIndex++] = (MenuState){
            currentMenu,
            itemCount,
            selected,
            scroll
        };

        currentMenu = item->children;
        itemCount = item->childCount;
        selected = 0;
        scroll = 0;
    }else if(item->action){
        item->action();
    }
}

void UIState::Back(void){
    if(parentIndex > 0){
        MenuState prev = parentStack[--parentIndex];

        currentMenu = prev.menu;
        itemCount = prev.count;
        selected = prev.selected;
        scroll = prev.scroll;
    }
}

void UIState::DrawMenu(void){
    for(int i = 0; i < TFT_VISIBLE_ITEMS; i++){
        int idx = i + scroll;
        if(idx >= itemCount) break;
        
        int y = i * 20;

        if(idx == selected){
            DrawRectangle(0 + REACTOR_WIDTH, y - 2, TFT_WIDTH, 20, DARKGRAY);
            DrawTextEx(font, ">", (Vector2){2.0 + REACTOR_WIDTH, (float)y}, 16, 1, YELLOW);
            DrawTextEx(font, currentMenu[idx].name, (Vector2){11.0 + REACTOR_WIDTH, (float)y}, 16, 0.5, YELLOW);
        }else{
            DrawTextEx(font, currentMenu[idx].name, (Vector2){11.0 + REACTOR_WIDTH, (float)y}, 16, 0.5, GREEN);
        }
    }
}

void UIState::HandleInput(bool up, bool down, bool enter, bool back){

    if(down){
        selected++;
        if(selected >= itemCount)
            selected = itemCount - 1;
    }else if(up){
        selected--;
        if(selected < 0)
            selected = 0;
    }

    if(selected >= scroll + TFT_VISIBLE_ITEMS)
        scroll = selected - TFT_VISIBLE_ITEMS + 1;

    if(selected < scroll)
        scroll = selected;

    if(enter)
        Enter();
    else if(back)
        Back();
}

void OpenSongs(void){
    songBrowser.LoadSongs(MUSICS_DIRECTORY);
    app.currentScreen = SCREEN_SONG_BROWSER;
}

void SongBrowser::LoadSongs(const std::string path){
    songs.clear();

    struct dirent *entry;
    DIR *dir = opendir(path.c_str());
    if(dir == NULL){
        printf("Error: Could not open musics directory! [%s]\n", MODULE_NAME);
        while(1);
    }

    while((entry = readdir(dir))){
        if(!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, ".."))
            continue;
        songs.push_back(entry->d_name);
    }
    selected = 0;
    scroll = 0;
}

void SongBrowser::HandleInput(bool up, bool down, bool enter, bool back){

    if(down){
        selected++;
        if(selected >= (int)songs.size())
            selected = songs.size() - 1;
    }

    if(up){
        selected--;
        if(selected < 0)
            selected = 0;
    }

    if(selected >= scroll + TFT_VISIBLE_ITEMS)
        scroll = selected - TFT_VISIBLE_ITEMS + 1;
    
    if(selected < scroll)
        scroll = selected;
    
    if(enter){
        if(songs.empty())   return;
        app.selectedSong = songs[selected];
        app.currentScreen = SCREEN_AUDIO_PLAYER;
        app.isPlaying = true;
    }

    if(back){
        app.currentScreen = SCREEN_MENU;
    }
}

void SongBrowser::DrawSongs(void){
    for(int i = 0; i < TFT_VISIBLE_ITEMS; i++){
        int idx = i + scroll;
        if(idx >= (int)songs.size()) break;
        
        int y = i * 20;

        if(idx == selected){
            DrawRectangle(0 + REACTOR_WIDTH, y - 2, TFT_WIDTH, 20, DARKGRAY);
            DrawTextEx(font, ">", (Vector2){2.0 + REACTOR_WIDTH, y}, 16, 1, YELLOW);
            DrawTextEx(font, songs[idx].c_str(), (Vector2){11.0 + REACTOR_WIDTH, y}, 16, 0.5, YELLOW);
        }else{
            DrawTextEx(font, songs[idx].c_str(), (Vector2){11.0 + REACTOR_WIDTH, y}, 16, 0.5, GREEN);
        }
    }
}

void AudioPlayerMenu::DrawPlayer(void){
    DrawTextEx(font, "NOW PLAYING", {10.0 + REACTOR_WIDTH, 20.0}, 20, 1, SKYBLUE);
    DrawTextEx(font, app.selectedSong.c_str(), {10.0 + REACTOR_WIDTH, 60.0}, 16, 1, GREEN);
}

void AudioPlayerMenu::HandleInput(bool back){
    if(back){
        app.currentScreen = SCREEN_SONG_BROWSER;
        app.isPlaying = false;
    }
}


void UpdateGUI(void){
    BeginDrawing();
    ClearBackground(BLACK);

    switch(app.currentScreen){

        case SCREEN_MENU:
            ui.DrawMenu();
            break;
        
        case SCREEN_SONG_BROWSER:
            songBrowser.DrawSongs();
            break;
        
        case SCREEN_AUDIO_PLAYER:
            audioPlayerMenu.DrawPlayer();
            break;
    }

    char valueL[20];
    char valueR[20];
    sprintf(valueL, "%llu", reactor_avg_left);
    sprintf(valueR, "%llu", reactor_avg_left);
    // DrawTextEx(font, valueL, {0, 0}, 16, 0.5, GREEN);
    // DrawTextEx(font, valueR, {0, 20}, 16, 0.5, GREEN);


    DrawCircle(REACTOR_WIDTH*(1 / 4.0), REACTOR_HEIGHT * (1 / 4.0), 10.0, reactor_avg_left > 19000 ? RED : DARKGRAY);
    DrawCircle(REACTOR_WIDTH*(1 / 4.0), REACTOR_HEIGHT * (1 / 2.0), 10.0, reactor_avg_left > 17500 ? YELLOW : DARKGRAY);
    DrawCircle(REACTOR_WIDTH*(1 / 4.0), REACTOR_HEIGHT - REACTOR_HEIGHT * (1 / 4.0), 10.0, reactor_avg_left > 16000 ? GREEN : DARKGRAY);

    DrawCircle(REACTOR_WIDTH - REACTOR_WIDTH*(1 / 4.0), REACTOR_HEIGHT * (1 / 4.0), 10.0, reactor_avg_left > 19000 ? RED : DARKGRAY);
    DrawCircle(REACTOR_WIDTH - REACTOR_WIDTH*(1 / 4.0), REACTOR_HEIGHT * (1 / 2.0), 10.0, reactor_avg_left > 17500 ? YELLOW : DARKGRAY);
    DrawCircle(REACTOR_WIDTH - REACTOR_WIDTH*(1 / 4.0), REACTOR_HEIGHT - REACTOR_HEIGHT * (1 / 4.0), 10.0, reactor_avg_left > 16000 ? GREEN : DARKGRAY);

    DrawFPS(18, 18);

    EndDrawing();
}