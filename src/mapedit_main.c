#include "mapedit_main.h"
#include "me_print_macros.h"

#include "pd_path.h"
#include "pd_string_view.h"

#include <inttypes.h>
#include <stdlib.h>
#include <memory.h>

s_global StringView titleSV     = { .data = "RIVER2D MAP EDITOR",    .size = 18};
s_global StringView newSV       = { .data = "NEW PROJECT",           .size = 11};
s_global StringView loadSV      = { .data = "LOAD PROJECT",          .size = 12};
s_global StringView saveSV      = { .data = "SAVE PROJECT",          .size = 12};
s_global StringView saveasSV    = { .data = "SAVE AS",               .size = 7};
s_global StringView quitSV      = { .data = "QUIT",                  .size = 4};
s_global StringView closeSV     = { .data = "CLOSE",                 .size = 5};
s_global StringView collisionSV = { .data = "TOGGLE COLLISION",      .size = 16};
s_global StringView animationSV = { .data = "EDIT ANIMATION FRAMES", .size = 21};

void meInit
(
    EngineData *engine,
    EditorData *editor
){
    rvLoadImage_file(engine, pdCstrSV("assets/background.qoi"),
                           &engine->planes[ME_PLANE_BACKGROUND],
                           RV_CHANNELS_4_FLIP, 8);
    if(!engine->planes[ME_PLANE_BACKGROUND].data)
    {
        ME_ERROR("unable to load background image.");
    }

    rvLoadImage_file(engine, pdCstrSV("assets/black.qoi"),
                           &engine->planes[ME_PLANE_VOID],
                           RV_CHANNELS_4_FLIP, 8);
    if(!engine->planes[ME_PLANE_VOID].data)
    {
        ME_ERROR("unable to load black image.");
    }

    rvLoadImage_file(engine, pdCstrSV("assets/collision.qoi"),
                           &engine->planes[ME_PLANE_COLLISION],
                           RV_CHANNELS_4_FLIP, 8);
    if(!engine->planes[ME_PLANE_COLLISION].data)
    {
        ME_ERROR("unable to load darken image.");
    }

    rvLoadImage_file(engine, pdCstrSV("assets/highlight.qoi"),
                           &engine->planes[ME_PLANE_HIGHLIGHT],
                           RV_CHANNELS_4_FLIP, 8);
    if(!engine->planes[ME_PLANE_HIGHLIGHT].data)
    {
        ME_ERROR("unable to load highlight image.");
    }

    rvLoadImage_file(engine, pdCstrSV("assets/highlight_solid.qoi"),
                           &engine->planes[ME_PLANE_HIGHLIGHT_SOLID],
                           RV_CHANNELS_4_FLIP, 8);
    if(!engine->planes[ME_PLANE_HIGHLIGHT_SOLID].data)
    {
        ME_ERROR("unable to load solid highlight image.");
    }

    rvLoadImage_file(engine, pdCstrSV("assets/saving.qoi"),
                           &engine->planes[ME_PLANE_ICON_SAVING],
                           RV_CHANNELS_4_FLIP, 8);
    if(!engine->planes[ME_PLANE_ICON_SAVING].data)
    {
        ME_ERROR("unable to load saving icon.");
    }
    rvLoadImage_file(engine, pdCstrSV("assets/saved.qoi"),
                           &engine->planes[ME_PLANE_ICON_SAVED],
                           RV_CHANNELS_4_FLIP, 8);
    if(!engine->planes[ME_PLANE_ICON_SAVED].data)
    {
        ME_ERROR("unable to load saved icon.");
    }

    rvLoadImage_file(engine, pdCstrSV("assets/cursor_default.qoi"),
                           &engine->planes[ME_PLANE_CURSOR_DEFAULT],
                           RV_CHANNELS_4_FLIP, 8);
    if(!engine->planes[ME_PLANE_CURSOR_DEFAULT].data)
    {
        ME_ERROR("unable to load default cursor.");
    }
    rvLoadImage_file(engine, pdCstrSV("assets/cursor_hover.qoi"),
                           &engine->planes[ME_PLANE_CURSOR_HOVER],
                           RV_CHANNELS_4_FLIP, 8);
    if(!engine->planes[ME_PLANE_CURSOR_HOVER].data)
    {
        ME_ERROR("unable to load hover cursor.");
    }
    rvLoadImage_file(engine, pdCstrSV("assets/cursor_place.qoi"),
                           &engine->planes[ME_PLANE_CURSOR_PLACE],
                           RV_CHANNELS_4_FLIP, 8);
    if(!engine->planes[ME_PLANE_CURSOR_PLACE].data)
    {
        ME_ERROR("unable to load place cursor.");
    }

    rvLoadImage_file(engine, pdCstrSV("assets/font_default_16.qoi"),
                           &engine->planes[ME_PLANE_FONT16],
                           RV_CHANNELS_4_FLIP, 8);
    if(!engine->planes[ME_PLANE_FONT16].data)
    {
        ME_ERROR("unable to load font image.");
    }

    editor->tilesize     = 32;
    editor->selectMult   = 1;
    editor->mapLayers    = 10;
    editor->currentLayer = 1;

    rvCreateImage(engine, &engine->planes[ME_PLANE_CURSOR_NULL], 32, 32);
    rvCreateImage(engine, &engine->planes[ME_PLANE_CURRENTFILE], 32, 32);
    rvCreateImage(engine, &engine->planes[ME_PLANE_MAINMENU],
                        engine->backbuffer.width, engine->backbuffer.height);
    rvCreateImage(engine, &engine->planes[ME_PLANE_PAUSEMENU],
                        engine->backbuffer.width, engine->backbuffer.height);
    rvCreateImage(engine, &engine->planes[ME_PLANE_TILEPICKER],
                        engine->backbuffer.width, engine->backbuffer.height);

    u08 charsize = 16;
    u08 hSpacing = 1;
    u08 vSpacing = 2;
    u08 elements = 3;

    rvCreateImage(engine, &engine->planes[ME_PLANE_CONTEXTMENU],
                        (charsize + hSpacing * 2) * (u32)animationSV.size,
                        (charsize + vSpacing * 2) * elements);

    // always show, for now.
    engine->config.choices |= ME_CHOICE_SHOW_FPS_BIT;

    if(engine->config.choices & ME_CHOICE_SHOW_FPS_BIT)
    {
        StringView initial = pdCstrSV("FPS: ????");

        rvLoadTextSettings textSet = {0};
        textSet.image    = &engine->planes[ME_PLANE_FPS];
        textSet.sv       = &initial;
        textSet.font     = ME_PLANE_FONT16;
        textSet.charsize = 16;
        textSet.spacing  = 1;

        rvLoadText(engine, &textSet);
    }

    // JANKY: I'm loading text by creating a button, then overwriting it, like for the
    // title.
    rvButtonSettings set = {0};
    set.img      = &engine->planes[ME_PLANE_MAINMENU];
    set.name     = &titleSV;
    set.font     = ME_PLANE_FONT16;
    set.charsize = charsize;
    set.spacing  = hSpacing;
    set.point.x  = 0.5f;
    set.point.y  = 0.2f;
    set.button   = &editor->newButton;
    rvCreateButton(engine, &set);

    set.img = &engine->planes[ME_PLANE_PAUSEMENU];
    rvCreateButton(engine, &set);

    set.img     = &engine->planes[ME_PLANE_MAINMENU];
    set.name    = &newSV;
    set.point.y = 0.4f;
    rvCreateButton(engine, &set);

    set.img = &engine->planes[ME_PLANE_PAUSEMENU];
    rvCreateButton(engine, &set);

    set.img     = &engine->planes[ME_PLANE_MAINMENU];
    set.name    = &loadSV;
    set.point.y = 0.48f;
    set.button  = &editor->loadButton;
    rvCreateButton(engine, &set);

    set.img = &engine->planes[ME_PLANE_PAUSEMENU];
    rvCreateButton(engine, &set);

    set.name    = &saveSV;
    set.point.y = 0.56f;
    set.button  = &editor->saveButton;
    rvCreateButton(engine, &set);

    set.name    = &saveasSV;
    set.point.y = 0.64f;
    set.button  = &editor->saveasButton;
    rvCreateButton(engine, &set);

    set.img     = &engine->planes[ME_PLANE_MAINMENU];
    set.name    = &quitSV;
    set.point.y = 0.8f;
    set.button  = &editor->quitButton;
    rvCreateButton(engine, &set);

    set.img = &engine->planes[ME_PLANE_PAUSEMENU];
    rvCreateButton(engine, &set);

    f32 bufHeight = (f32)engine->backbuffer.height;

    set.name      = &closeSV;
    set.img       = &engine->planes[ME_PLANE_TILEPICKER];
    set.point.x   = 0.1f + set.charsize / (bufHeight * 2);
    set.point.y   = 0.9f - set.charsize / bufHeight;
    set.button    = &editor->closeButton;
    set.alignment = RV_ALIGN_BOTTOMLEFT;
    rvCreateButton(engine, &set);

    set.name      = &collisionSV;
    set.img       = &engine->planes[ME_PLANE_CONTEXTMENU];
    set.button    = &editor->collisionButton;
    set.point.x   = 0.0f;
    set.point.y   = 0.0f;
    set.alignment = RV_ALIGN_TOPLEFT;
    rvCreateButton(engine, &set);

    set.name    = &animationSV;
    set.img     = &engine->planes[ME_PLANE_CONTEXTMENU];
    set.point.y = (f32)(charsize + vSpacing) /
                  (f32)engine->planes[ME_PLANE_CONTEXTMENU].height;
    set.button  = &editor->animationButton;
    rvCreateButton(engine, &set);

    char listed[4096 * 12];

    StringView dir    = pdCstrSV("assets/custom/");
    StringView ls     = pdListFiles(dir, listed);
    StringView folder = pdCstrSV("assets/custom/");

    for(u16 i = 0; i < dir.size; ++i)
    {
        StringView file = pdSVFindByDelim(ls, ';', i);
        if(!file.data || !file.size)
        {
            break;
        }

        char *expanded_cstr = calloc(4096, 1);
        pdSVConcat(folder, file, expanded_cstr);

        StringView expanded = pdCstrSV(expanded_cstr);

        if(!pdSVFind(pdCstrSV(".qoi"), expanded))
        {
            free((void*)expanded.data);
            continue;
        }

        RiverImage tmp;

        rvLoadImage_file(engine, expanded, &tmp, RV_CHANNELS_4_FLIP, 8);
        rvAppendImage(engine, &tmp, &engine->planes[ME_PLANE_TILESHEET],
                            RV_VERTICAL);

        rvDestroyImage(&tmp);
        free((void*)expanded.data);
    }

    // NOTE: next subject to change, no? need be able to vary these two
    editor->mapWidth  = engine->config.canvasWidth  / editor->tilesize;
    editor->mapHeight = engine->config.canvasHeight / editor->tilesize;

    u64 tilecount  = editor->mapLayers * editor->mapWidth * editor->mapHeight;
    editor->placedTiles = malloc(tilecount * sizeof(TileIndex));
    for(u64 i = 0; i < tilecount; ++i)
    {
        editor->placedTiles[i].x = U16MAX;
    }

    u32 sheetCountX = engine->planes[ME_PLANE_TILESHEET].width /
                           editor->tilesize;

    u32 sheetCountY = engine->planes[ME_PLANE_TILESHEET].height /
                           editor->tilesize;

    editor->tileData = calloc(sheetCountX * sheetCountY, sizeof(TileMetadata));
    editor->actions  = malloc(ME_MAX_ACTIONS * sizeof(Action));
    for(u32 i = 0; i < ME_MAX_ACTIONS; ++i)
    {
        editor->actions[i].stroke_start.s  = I64MIN;
        editor->actions[i].stroke_start.ns = I64MIN;
    }

    if(!editor->inputBuffer.data)
    {
        editor->inputBuffer = pdCstrStr("unnamed_project");
    }

    RiverTime now = rvQueryTime();
    editor->lastPresentTime         = now;
    editor->lastSaveTime.s          = 1;
    editor->lastSaveTime.ns         = 1;
    engine->controls.lastScrollTime = now;

    char *buf = calloc(256, 1);
    editor->inputBuffer.data = buf;
    editor->inputBuffer.size = 256;

    engine->controls.buttoncodes[ME_BUTTON_LEFTM]   = RV_MOUSE1;
    engine->controls.buttoncodes[ME_BUTTON_RIGHTM]  = RV_MOUSE2;
    engine->controls.buttoncodes[ME_BUTTON_MIDDLEM] = RV_MOUSE3;

    engine->controls.keycodes[ME_KEY_LSHIFT]     = RV_ASCII_LSHIFT;
    engine->controls.keycodes[ME_KEY_RSHIFT]     = RV_ASCII_RSHIFT;
    engine->controls.keycodes[ME_KEY_LCTRL]      = RV_ASCII_LCTRL;
    engine->controls.keycodes[ME_KEY_RCTRL]      = RV_ASCII_RCTRL;
    engine->controls.keycodes[ME_KEY_ENTER]      = RV_ASCII_ENTER;
    engine->controls.keycodes[ME_KEY_BACKSPACE]  = RV_ASCII_BACKSPACE;
    engine->controls.keycodes[ME_KEY_DELETE]     = RV_ASCII_DELETE;
    engine->controls.keycodes[ME_KEY_MENU]       = RV_ASCII_ESCAPE;
    engine->controls.keycodes[ME_KEY_HOTBAR]     = RV_ASCII_TAB;
    engine->controls.keycodes[ME_KEY_UNDO]       = 'z';
    engine->controls.keycodes[ME_KEY_REDO]       = 'y';
    engine->controls.keycodes[ME_KEY_LAYER0]     = '0';
    engine->controls.keycodes[ME_KEY_LAYER1]     = '1';
    engine->controls.keycodes[ME_KEY_LAYER2]     = '2';
    engine->controls.keycodes[ME_KEY_LAYER3]     = '3';
    engine->controls.keycodes[ME_KEY_LAYER4]     = '4';
    engine->controls.keycodes[ME_KEY_LAYER5]     = '5';
    engine->controls.keycodes[ME_KEY_LAYER6]     = '6';
    engine->controls.keycodes[ME_KEY_LAYER7]     = '7';
    engine->controls.keycodes[ME_KEY_LAYER8]     = '8';
    engine->controls.keycodes[ME_KEY_LAYER9]     = '9';
    engine->controls.keycodes[ME_KEY_REDO]       = 'y';
    engine->controls.keycodes[ME_KEY_UNDO]       = 'z';
    engine->controls.keycodes[ME_KEY_DECREASE]   = '-';
    engine->controls.keycodes[ME_KEY_INCREASE]   = '=';
    engine->controls.keycodes[ME_KEY_SAVE]       = 's';
    engine->controls.keycodes[ME_KEY_QUIT]       = 'q';
    engine->controls.keycodes[ME_KEY_TILEPICKER] = 't';
    engine->controls.keycodes[ME_KEY_WIREFRAME]  = 'w';
    engine->controls.keycodes[ME_KEY_UP]         = RV_ASCII_UP;
    engine->controls.keycodes[ME_KEY_DOWN]       = RV_ASCII_DOWN;
    engine->controls.keycodes[ME_KEY_LEFT]       = RV_ASCII_LEFT;
    engine->controls.keycodes[ME_KEY_RIGHT]      = RV_ASCII_RIGHT;

    editor->currentState = ME_STATE_MENU;
}

int32_t meShutdown
(
    EditorData *editor
){
    free(editor->placedTiles);
    free(editor->tileData);

    free(editor->actions);
    if(editor->inputBuffer.data)
    {
        free((void*)editor->inputBuffer.data);
    }
    return 0;
}

void meChangeState
(
    EditorData *editor,
    u08        nextState
){
    if(editor->currentState == nextState)
    {
        ME_WARN("trying to change state to the same state: %u.", editor->currentState);
        return;
    }

    if(nextState == ME_STATE_MENU)
    {
        editor->iButton = 0;
    }

    editor->previousState = editor->currentState;
    editor->currentState  = nextState;
}

void meUpdate
(
    EngineData *engine,
    EditorData *editor
){
    if(editor->currentState == ME_STATE_MENU)
    {
        meDrawMainMenu(engine, editor);
        mePollMainMenu(engine, editor);
    }
    else if(editor->currentState == ME_STATE_EDIT)
    {
        meDrawEditor(engine, editor);
        mePollEditor(engine, editor);
    }
    else if(editor->currentState == ME_STATE_LOAD)
    {
        meDrawFilePicker(engine);
        mePollLoadFile(engine, editor);
    }
    else if(editor->currentState == ME_STATE_SAVEAS)
    {
        meDrawFilePicker(engine);
        mePollSaveFile(engine, editor);
    }
    else
    {
        ME_ERROR("invalid state: %u, previous: %u.",
                 editor->currentState, editor->previousState);
    }

    ++editor->runningFrames;
}

void mePresent
(
    EngineData *engine,
    EditorData *editor
){
    rvBltBuffer(engine);
    editor->lastPresentTime = rvQueryTime();
}
