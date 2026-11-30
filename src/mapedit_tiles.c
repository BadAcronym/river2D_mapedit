#include "mapedit_main.h"

#include <math.h>

f_internal void incrementAction
(
    EditorData *editor
){
    if(++editor->currentAction > ME_MAX_ACTIONS - 1)
    {
        editor->currentAction = 0;
    }
}

f_internal void decrementAction
(
    EditorData *editor
){
    if(editor->currentAction == 0)
    {
        editor->currentAction = ME_MAX_ACTIONS - 1;
    }
    else
    {
        --editor->currentAction;
    }
}

f_internal void readAction_undo
(
    EditorData *editor
){
    Action action = editor->actions[editor->currentAction];
    editor->placedTiles[action.mapIndex] = action.prevTile;
}

f_internal void readAction_redo
(
    EditorData *editor
){
    Action action = editor->actions[editor->currentAction];
    editor->placedTiles[action.mapIndex] = action.newTile;
}

f_internal void writeAction
(
    EditorData *editor,
    u64        mapIndex,
    TileIndex  newTile
){
    TileIndex prevTile = editor->placedTiles[mapIndex];
    editor->placedTiles[mapIndex] = newTile;

    editor->actions[editor->currentAction].strokeStart = editor->lastActionStart;
    editor->actions[editor->currentAction].mapIndex    = mapIndex;
    editor->actions[editor->currentAction].prevTile    = prevTile;
    editor->actions[editor->currentAction].newTile     = newTile;
}

void mePlaceSelectedTiles
(
    EngineData *engine,
    EditorData *editor,
    u16        tileX,
    u16        tileY
){
    bool break_outer = false;
    u64  sliceSize   = editor->mapWidth * editor->mapHeight;
    u64  topLeft     = editor->currentLayer * sliceSize +
                       tileY * editor->mapWidth + tileX;
    u64 maxCurIndex  = sliceSize + editor->currentLayer * sliceSize - 1;

    if(topLeft > maxCurIndex)
    {
        topLeft = maxCurIndex;
    }

    for(u08 y = 0; y < editor->selectMult && !break_outer; ++y)
    {
        if(tileY + y > editor->mapHeight - 1)
        {
            break;
        }

        for(u08 x = 0; x < editor->selectMult; ++x)
        {
            if(tileX + x > editor->mapWidth - 1)
            {
                break;
            }

            u64 index = topLeft + y * editor->mapWidth + x;
            if(index > maxCurIndex)
            {
                break_outer = true;
                break;
            }

            TileIndex newTile = {0};
            newTile.x = editor->selectedX + x;
            newTile.y = editor->selectedY + y;

            u32 prev = editor->currentAction - 1;
            if(editor->currentAction == 0)
            {
                prev = ME_MAX_ACTIONS - 1;
            }
            Action prev_action = editor->actions[prev];

            i64 delta = rvDeltaTime_ns(&prev_action.strokeStart,
                                                 &editor->lastActionStart);

            u64 diff  = index - prev_action.mapIndex;
            u64 diffY = diff / editor->mapHeight;
            u64 diffX = diff % editor->mapWidth;
            bool backwards = false;

            if(prev_action.mapIndex > index)
            {
                diff  = prev_action.mapIndex - index;
                diffY = diff / editor->mapHeight;
                diffX = diff % editor->mapWidth;
                backwards = true;
            }

            if(delta || (!diffX && !diffY))
            {
                goto skipFill;
            }

            // FIXME: actually fill in gaps here, too
            // figure out a way to do selectMult-independent filling... 🤔
            // we need to jump far enough back in the action history for that,
            // selectMult * selectMult. 1^2 is still 1, but for a stencil of 2^2
            // we need to jump back 4.
            if(engine->controls.keymap & ME_BIT_LSHIFT)
            {
                goto skipFill;
            }

            u64 layerSize = editor->mapWidth * editor->mapHeight;

            if(backwards && !diffY && diffX > 1)
            {
                for(u64 i = diffX - 1; i > 0; --i)
                {
                    u64 fillIndex = index + i;
                    writeAction(editor, fillIndex, newTile);
                    incrementAction(editor);
                }
            }
            else if(!diffY && diffX > 1)
            {
                for(u64 i = diffX - 1; i > 0; --i)
                {
                    u64 fillIndex = index - i;
                    writeAction(editor, fillIndex, newTile);
                    incrementAction(editor);
                }
            }
            else if(backwards && !diffX && diffY > 1)
            {
                for(u64 i = diffY - 1; i > 0; --i)
                {
                    u64 rows          = i * editor->mapWidth;
                    u64 curLayerIndex = index % layerSize;

                    if(rows > curLayerIndex)
                    {
                        continue;
                    }

                    u64 fillIndex = index + rows;

                    writeAction(editor, fillIndex, newTile);
                    incrementAction(editor);
                }
            }
            else if(!diffX && diffY > 1)
            {
                for(u64 i = diffY - 1; i > 0; --i)
                {
                    u64 rows          = i * editor->mapWidth;
                    u64 curLayerIndex = index % layerSize;

                    if(rows > layerSize - curLayerIndex)
                    {
                        continue;
                    }

                    u64 fillIndex = index - rows;

                    writeAction(editor, fillIndex, newTile);
                    incrementAction(editor);
                }
            }

skipFill:
            writeAction(editor, index, newTile);
            incrementAction(editor);
        }
    }
}

void meUndo
(
    EditorData *editor
){
    Action currentAction;
    Action prevAction;

    if(editor->currentAction == 0)
    {
        prevAction = editor->actions[ME_MAX_ACTIONS - 1];
    }
    else
    {
        prevAction = editor->actions[editor->currentAction - 1];
    }

    if(prevAction.strokeStart.s  == I64MIN &&
       prevAction.strokeStart.ns == I64MIN
    ){
        return;
    }

    for(u32 undoCount = 0; undoCount < ME_MAX_ACTIONS; ++undoCount)
    {
        decrementAction(editor);
        currentAction = editor->actions[editor->currentAction];
        if(editor->currentAction == 0)
        {
            prevAction = editor->actions[ME_MAX_ACTIONS - 1];
        }
        else
        {
            prevAction = editor->actions[editor->currentAction - 1];
        }

        readAction_undo(editor);

        editor->currentLayer = (u08)floor((f64)currentAction.mapIndex /
                                              (editor->mapWidth * editor->mapHeight));

        i64 deltaNS = rvDeltaTime_ns(&prevAction.strokeStart,
                                               &currentAction.strokeStart);
        if(deltaNS != 0)
        {
            break;
        }
    }
}

void meRedo
(
    EditorData *editor
){
    Action currentAction = editor->actions[editor->currentAction];
    if(currentAction.strokeStart.s  == I64MIN &&
       currentAction.strokeStart.ns == I64MIN
    ){
        return;
    }

    Action prevAction;
    if(editor->currentAction == 0)
    {
        prevAction = editor->actions[ME_MAX_ACTIONS - 1];
    }
    else
    {
        prevAction = editor->actions[editor->currentAction - 1];
    }

    if(prevAction.strokeStart.s >= 0 && prevAction.strokeStart.ns >= 0 &&
       rvDeltaTime_ns(&currentAction.strokeStart, &prevAction.strokeStart) > 0
    ){
        return;
    }

    Action nextAction = {0};
    for(u32 undoCount = 0; undoCount < ME_MAX_ACTIONS; ++undoCount)
    {
        currentAction = editor->actions[editor->currentAction];
        if(editor->currentAction >= ME_MAX_ACTIONS - 1)
        {
            nextAction = editor->actions[0];
        }
        else
        {
            nextAction = editor->actions[editor->currentAction + 1];
        }

        readAction_redo(editor);
        editor->currentLayer = (u08)floor((f64)currentAction.mapIndex /
                                          (editor->mapWidth * editor->mapHeight));
        incrementAction(editor);

        i64 deltaNS = rvDeltaTime_ns(&nextAction.strokeStart,
                                         &currentAction.strokeStart);
        if(deltaNS != 0)
        {
            break;
        }
    }
}
