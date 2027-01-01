#include "core/stdafx.h"
#include "background.h"
#include "stagefile.h"
#include "field.h"
#include "effect.h"
#include "game.h"
#include "mother.h"
#include "../core/filectrl.h"
#include "../core/log.h"
#include "../core/screen.h"
#include <cstring>
#include <crtdbg.h>

BackGroundInf *g_BackGround, *g_BackGround2;

template <class T> static T *NextRecord(T *record, int bytes)
{
    return (T *)((BYTE *)record + bytes);
}

template <class T, class U> static T *CastAddress(T *, U address)
{
    return (T *)address;
}

BackGroundInf::BackGroundInf() noexcept
{
    DebugPrint("initialize BackGroundInf\n");
}

int BackGroundInf::Init(const char *name, int index)
{
    if (index == 0)
    {
        g_BackGround = this;
    }
    else
    {
        g_BackGround2 = this;
    }
    stage = g_GameData.getStage();
    if (load(name))
    {
        g_Log.addLogError(
            "ステージデータが読み込めません。データが壊れています\r\n");
        return -1;
    }

    scene.owner = this;
    scene.camera = g_Mother.camera[3];
    scene.camera.eye = FVector(0, 0, -600);
    scene.camera.direction = FVector(0, 300, 600);
    scene.camera.up = FVector(0, 1, 0);
    scene.camera.eyeOffset = FVector(0, 0, 0);
    scene.camera.directionOffset = FVector(0, 0, 0);
    scene.distance2 = 3100.0f * 3100.0f;

    calc = createCalcFuncStop(22 + index, calcFunc, this);
    draw = createDrawFuncStop(3 + index, drawFunc, this);
    draw2 = createDrawFuncStop(6 + index, drawFunc2, this);

    frame = 0;
    scene.time = 0;
    scene.direction.Init();
    scene.eye.Init();
    flags.visible = 1;
    return 0;
}

BackGroundInf::~BackGroundInf()
{
    DebugPrint("shutdown BackGroundInf\n");
    g_Func->deleteFunc(calc);
    g_Func->deleteFunc(draw);
    g_Func->deleteFunc(draw2);
    if (sprites)
    {
        auto sprite = sprites;
        for (int i = 0; i < header->sprites; ++i)
        {
            sprite->deleteData();
            ++sprite;
        }
        FREE_OBJECT(sprites);
    }
    for (int i = 0; i < 8; ++i)
    {
        scene.sprites[i].deleteData();
    }
    if (header)
    {
        FREE_OBJECT(header);
    }
    if (file)
    {
        FREE_OBJECT(file);
    }
    file = nullptr;
    if (scene.meshes[0])
    {
        DELETE_OBJECT(scene.meshes[0]);
    }
    if (scene.meshes[1])
    {
        DELETE_OBJECT(scene.meshes[1]);
    }
    if (!g_GameData.isState0())
    {
        g_Sprt->deleteSprtGroup(SPRT_GROUP_BACKGROUND + (stage & 1));
    }
    if (g_BackGround == this)
    {
        g_BackGround = nullptr;
    }
    if (g_BackGround2 == this)
    {
        g_BackGround2 = nullptr;
    }
}

int BackGroundInf::calcFunc(void *p)
{
    return static_cast<BackGroundInf *>(p)->Calc();
}
int BackGroundInf::drawFunc(void *p)
{
    return static_cast<BackGroundInf *>(p)->Draw();
}
int BackGroundInf::drawFunc2(void *p)
{
    return static_cast<BackGroundInf *>(p)->Draw2();
}

BackGroundInf *startBackGround(const char *name, int index)
{
    auto bg = NEW_OBJECT(BackGroundInf);
    if (!bg)
    {
        return nullptr;
    }
    if (bg->Init(name, index))
    {
        goto error;
    }
    return bg;
error:
    if (bg)
    {
        DELETE_OBJECT(bg);
    }
    return nullptr;
}

void BackGroundInf::Play()
{
    calc->setFuncActive();
    draw->setFuncActive();
    draw2->setFuncActive();

    int index = 0;
    for (int i = 0; i < header->objects; ++i)
    {
        objects[i]->flags = 1;
        auto part = &objects[i]->first;
        while (part->type >= 0)
        {
            group->initSprite(&sprites[index], part->script);
            part->index = short(index);
            ++index;
            part = NextRecord(part, part->length);
        }
    }
    scene.offset = 0;
}

int BackGroundInf::Calc()
{
    if (flags.finished)
    {
        return FUNC_NEXT;
    }
    if (flags.fadingIn && timer.Get() >= 60)
    {
        return FUNC_NEXT;
    }

    for (int i = 0; i < 3; ++i)
    {
        scene.camera.shift[i].x = 0;
        scene.camera.shift[i].y = 0;
    }
    scene.camera.eyeDelta = FVector(0, 0, 0);
    FVector forward = scene.camera.direction + scene.camera.directionOffset;
    GetNormal(&scene.camera.forward, &forward);
    scene.tint.value = 0x808080;
    if (!flags.fadingIn || timer.Get() < 30)
    {
        calcObjects();
        scene.runScript();
    }
    g_Mother.camera[3] = scene.camera;
    for (int i = 0; i < 8; ++i)
    {
        scene.sprites[i].anim();
    }
    scene.CalcMesh();
    ++frame;
    return FUNC_NEXT;
}

int BackGroundInf::calcObjects()
{
    for (int i = 0; i < header->objects; ++i)
    {
        auto object = objects[i];
        if (object->flags & 1)
        {
            int running = 0;
            auto part = &object->first;
            while (part->type >= 0)
            {
                auto sprite = &sprites[part->index];
                g_Sprt->animate(sprite);
                if (sprite->isPlaying())
                {
                    ++running;
                }
                part = NextRecord(part, part->length);
            }
            if (!running)
            {
                object->flags &= ~1;
            }
        }
        if (object->turn != 0 && !flags.pauseRotation)
        {
            object->rotation = normalizeAngle(object->rotation + object->turn);
        }
    }
    return 0;
}

void BackGroundSceneInf::CalcMesh()
{
    for (int i = 0; i < 2; ++i)
    {
        if (meshes[i])
        {
            auto point = meshes[i]->sourcePoints;
            FVector shift;
            Radian x = phaseX[i];
            Radian y = phaseY[i];
            sprtVERTEXC *vertex;
            if (meshMode == UpperWave)
            {
                meshes[i]->InitRect(-192, 0, 384, 128);
                vertex = meshes[i]->vertices;
                for (int col = 0; col < meshes[i]->cols; ++col)
                {
                    for (int row = 0; row < meshes[i]->rows; ++row)
                    {
                        vertex->rgba.a = 192;
                        float size = 24.0f - row * 24.0f / (meshes[i]->rows - 1);
                        shift.x = sinf(x) * size;
                        shift.y = sinf(y) * size;
                        if (col && row && col != meshes[i]->cols - 1 &&
                            row != meshes[i]->rows - 1)
                        {
                            vertex->position += shift;
                            vertex->position.z = 0;
                            point->z = 0;
                        }
                        x += PI / 4.7f;
                        ++point;
                        ++vertex;
                    }
                    y -= PI / 2.1f;
                }
                phaseX[i] += PI / 64;
                phaseY[i] += PI / 80;
            }
            else if (meshMode == FieldWave)
            {
                meshes[i]->InitRect(-192, 0, 384, 448);
                vertex = meshes[i]->vertices;
                for (int col = 0; col < meshes[i]->cols; ++col)
                {
                    for (int row = 0; row < meshes[i]->rows; ++row)
                    {
                        vertex->rgba.a = 192;
                        float size = 24.0f - row * 24.0f / (meshes[i]->rows - 1);
                        shift.x = sinf(x) * size;
                        shift.y = sinf(y) * size;
                        if (col && row && col != meshes[i]->cols - 1 &&
                            row != meshes[i]->rows - 1)
                        {
                            vertex->position += shift;
                            vertex->position.z = 0;
                            point->z = 0;
                        }
                        x += PI / 4.7f;
                        ++point;
                        ++vertex;
                    }
                    y -= PI / 2.1f;
                }
                phaseX[i] += PI / 64;
                phaseY[i] += PI / 80;
                meshTimes[i]++;
            }
        }
    }
}

void BackGroundInf::sendInterrupt(int event)
{
    if (sprites)
    {
        auto sprite = sprites;
        for (int i = 0; i < header->sprites; ++i)
        {
            sprite->sendAnimInterrupt(event);
            ++sprite;
        }
    }
    for (int i = 0; i < 8; ++i)
    {
        scene.sprites[i].sendAnimInterrupt(event);
    }
}

void BackGroundSceneInf::setFog(int frames, int mode, const FogInf &next)
{
    fog.setLength(frames);
    fog.setType(mode);
    fog.setStart(camera.fog);
    fog.setDest(next);
    fog.start();
}

int StageObjectInf::checkClip(const FVector &pos,
                              float distance2,
                              CameraInf *camera)
{
    FVector points[16], half, projected[16];
    FMatrix world;

    points[0] = origin + pos;
    points[0] = points[0] - (camera->eye + camera->eyeOffset);
    if (getLengthSq(points[0]) > distance2)
    {
        return 1;
    }
    if (noClip)
    {
        return 0;
    }

    half = size / 2;
    points[0].x = origin.x + half.x;
    points[0].y = origin.y + half.y;
    points[0].z = origin.z + half.z;
    points[1].x = origin.x + half.x;
    points[1].y = origin.y + half.y;
    points[1].z = origin.z - half.z;
    points[2].x = origin.x + half.x;
    points[2].y = origin.y - half.y;
    points[2].z = origin.z + half.z;
    points[3].x = origin.x + half.x;
    points[3].y = origin.y - half.y;
    points[3].z = origin.z - half.z;
    points[4].x = origin.x - half.x;
    points[4].y = origin.y + half.y;
    points[4].z = origin.z + half.z;
    points[5].x = origin.x - half.x;
    points[5].y = origin.y + half.y;
    points[5].z = origin.z - half.z;
    points[6].x = origin.x - half.x;
    points[6].y = origin.y - half.y;
    points[6].z = origin.z + half.z;
    points[7].x = origin.x - half.x;
    points[7].y = origin.y - half.y;
    points[7].z = origin.z - half.z;
    points[8].x = origin.x;
    points[8].y = origin.y - half.y;
    points[8].z = origin.z - half.z;
    points[9].x = origin.x;
    points[9].y = origin.y + half.y;
    points[9].z = origin.z - half.z;
    points[10].x = origin.x;
    points[10].y = origin.y - half.y;
    points[10].z = origin.z + half.z;
    points[11].x = origin.x;
    points[11].y = origin.y + half.y;
    points[11].z = origin.z + half.z;
    points[12].x = origin.x;
    points[12].y = origin.y - half.y;
    points[12].z = origin.z;
    points[13].x = origin.x;
    points[13].y = origin.y + half.y;
    points[13].z = origin.z;
    points[14].x = origin.x;
    points[14].y = origin.y - half.y;
    points[14].z = origin.z - half.z / 2;
    points[15].x = origin.x;
    points[15].y = origin.y + half.y;
    points[15].z = origin.z + half.z / 2;

    world = identityMatrix;
    D3DXMatrixTranslation((D3DXMATRIX *)&world, pos.x, pos.y, pos.z);
    D3DXVec3ProjectArray((D3DXVECTOR3 *)projected,
                         sizeof(FVector),
                         (D3DXVECTOR3 *)points,
                         sizeof(FVector),
                         &camera->viewport,
                         &camera->projection,
                         &camera->view,
                         (D3DXMATRIX *)&world,
                         16);
    float minX = 0.f + SCREEN_WIDTH + 8 + camera->viewport.X;
    float minY = 0.f + SCREEN_HEIGHT + 8 + camera->viewport.Y;
    float maxX = 0.f - 8 + camera->viewport.X;
    float maxY = 0.f - 8 + camera->viewport.Y;
    for (unsigned i = 0; i < 16; ++i)
    {
        if (projected[i].z >= 0 && projected[i].z <= 1)
        {
            if (projected[i].x < minX)
            {
                minX = projected[i].x;
            }
            if (projected[i].x > maxX)
            {
                maxX = projected[i].x;
            }
            if (projected[i].y < minY)
            {
                minY = projected[i].y;
            }
            if (projected[i].y > maxY)
            {
                maxY = projected[i].y;
            }
        }
    }
    if (maxX >= 0.f + camera->viewport.X &&
        minX <= 0.f + SCREEN_WIDTH + camera->viewport.X &&
        maxY >= 0.f + camera->viewport.Y &&
        minY <= 0.f + SCREEN_HEIGHT + camera->viewport.Y)
    {
        return 0;
    }
    return 1;
}

void BackGroundSceneInf::draw(int layer)
{
    for (int i = 0; i < 8; ++i)
    {
        if (sprites[i].getTileData() && layers[i] == layer)
        {
            g_Mother.setCamera(3);
            g_Mother.setModeFogOff();
            g_Sprt->flush();
            g_Mother.setZWriteOff();
            if (sprites[i].getTileData())
            {
                sprites[i].draw();
            }
            g_Mother.setZWriteOn();
            g_Mother.setCameraStage(3);
        }
    }
}

int BackGroundInf::drawLayer(int layer)
{
    StagePlacement *item = placements;
    int zWrite = 1;
    auto s = &scene;
    s->draw(layer);
    g_Sprt->flush();
    g_Mother.setModeFogOn();
    g_Mother.setCameraStage(3);
    g_Sprt->setModeFilter(1);
    StageObjectInf *object;
    StagePrimitive *part;
    SprtInf *sprite;
    float angle;
    while (item->object >= 0)
    {
        object = objects[item->object];
        if (object->layer != layer)
        {
            goto next;
        }
        {
            FVector location(item->x, item->y, item->z);
            if (object->checkClip(location, scene.distance2, &g_Mother.camera[3]))
            {
                ++culled;
                item->visible = 0;
                goto next;
            }
            object->flags |= 2;
            part = &object->first;
            while (part->type >= 0)
            {
                sprite = &sprites[part->index];
                switch (part->type)
                {
                case 0:
                    angle = sprite->getRotateY();
                    if (sprite->flags.drawMode >= 4)
                    {
                        D3DXVECTOR3 pos;
                        D3DXMATRIX matrix;
                        pos.x = part->x;
                        pos.y = part->y;
                        pos.z = part->z;
                        if (object->rotation != 0.f)
                        {
                            D3DXVECTOR3 rotated;
                            D3DXMatrixIdentity(&matrix);
                            D3DXMatrixRotationY(&matrix, object->rotation);
                            D3DXVec3TransformCoord(&rotated, &pos, &matrix);
                            pos = rotated;
                            sprite->setRotateY(
                                normalizeAngle(angle + object->rotation));
                        }
                        sprite->world.x = pos.x + item->x;
                        sprite->world.y = pos.y + item->y;
                        sprite->world.z = pos.z + item->z;
                        if (part->width != 0.f)
                        {
                            sprite->setScaleW(part->width /
                                              sprite->getTileData()->width);
                        }
                        if (part->height != 0.f)
                        {
                            sprite->setScaleH(part->height /
                                              sprite->getTileData()->height);
                        }
                    }
                    if (sprite->flags.drawMode == 8 || sprite->flags.drawMode == 24)
                    {
                        g_Mother.setModeFogOn();
                    }
                    else
                    {
                        g_Mother.setModeFogOff();
                    }
                    if (sprite->flags.noZWrite)
                    {
                        g_Mother.setZWriteOff();
                        zWrite = 0;
                    }
                    else
                    {
                        g_Mother.setZWriteOn();
                        zWrite = 1;
                    }
                    g_Sprt->drawSprt(sprite);
                    sprite->setRotateY(angle);
                    ++primitives;
                    break;
                }
                part = NextRecord(part, part->length);
            }
            item->visible = 1;
            ++shown;
        }
    next:
        ++item;
    }
    g_Mother.setZWriteOff();
    g_Sprt->resetDraw();
    g_Sprt->flush();
    return 0;
}

int BackGroundInf::load(const char *name)
{
    if (loadStage(name))
    {
        return -1;
    }
    return 0;
}

int BackGroundInf::loadStage(const char *name)
{
    if (!file)
    {
        file = fileLoad(getDataPath(name), &size, 0);
        if (!file)
        {
            return -1;
        }
    }
    header = ALLOCATE(StageFileHeaderInf, size);
    std::memcpy(header, file, size);
    if (!(group = g_Sprt->preloadAnim(SPRT_GROUP_BACKGROUND + (stage & 1), header->animation)))
    {
        g_Log.addLog("ステージデータが見つかりません。データが壊れています\r\n");
        return -1;
    }
    objects = CastAddress(objects, &header[1]);
    placements =
        CastAddress(placements, header->placementOffset + std::uintptr_t(header));
    script = CastAddress(script, header->scriptOffset + std::uintptr_t(header));
    for (int i = 0; i < header->objects; ++i)
    {
        objects[i] =
            (StageObjectInf *)(std::uintptr_t(objects[i]) + std::uintptr_t(header));
    }
    sprites = (SprtInf *)g_Memory->debug_alloc(sizeof(SprtInf) * header->sprites,
                                               __FILE__);
    std::memset(sprites, 0, sizeof(SprtInf) * header->sprites);
    return 0;
}

int BackGroundInf::Draw2()
{
    if (flags.finished)
    {
        return FUNC_NEXT;
    }
    if (!flags.fadingIn || timer.Get() < 60)
    {
        g_Sprt->flush();
        scene.camera.shift[0].x = g_Mother.camera[3].shift[2].x;
        scene.camera.shift[0].y = g_Mother.camera[3].shift[2].y;
        g_Mother.camera[3] = scene.camera;
        g_Mother.setCameraStage(3);
        g_Mother.setModeFogOff();
        g_Mother.setZWriteOff();
        g_Mother.SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
        g_Sprt->Draw(LAYER_STAGE_BACK);
        g_Mother.SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
        g_Sprt->Draw(LAYER_STAGE_DEPTH);
        g_Mother.SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
        g_Mother.SetRenderState(D3DRS_FOGCOLOR, scene.camera.fog.packed);
        g_Mother.SetRenderState(D3DRS_FOGSTART, *(DWORD *)&scene.camera.fog.start);
        g_Mother.SetRenderState(D3DRS_FOGEND, *(DWORD *)&scene.camera.fog.end);
    }
    if (flags.fadingIn)
    {
        if (timer.Get() < 30)
        {
            // Draw handles the handover. Keep the tint for the remaining layers.
        }
        else
        {
            scene.tint.a = 0;
        }
    }
    if (flags.visible)
    {
        g_Mother.setZWriteOff();
        g_Mother.setModeFogOn();
        drawLayer(8);
        drawLayer(9);
        drawLayer(10);
        drawLayer(11);
        g_Sprt->flush();
    }
    g_Sprt->resetDrawTint();
    if (timer.Get() > 0)
    {
        timer--;
        if (timer <= 0)
        {
            scene.tint.a = 255;
            if (flags.fadingOut)
            {
                flags.finished = 1;
            }
            scene.tint.value = 0xffffff;
            flags.fadingOut = 0;
            flags.fadingIn = 0;
        }
    }
    g_Mother.setZWriteOff();
    g_Mother.SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
    g_Mother.setModeFogOff();
    return FUNC_NEXT;
}

int BackGroundInf::Draw()
{
    if (flags.finished)
    {
        return FUNC_NEXT;
    }
    if (!flags.fadingIn || timer.Get() < 60)
    {
        g_Sprt->flush();
        scene.camera.shift[0].x = g_Mother.camera[3].shift[2].x;
        scene.camera.shift[0].y = g_Mother.camera[3].shift[2].y;
        g_Mother.camera[3] = scene.camera;
        g_Mother.setCameraStage(3);
        g_Mother.setZWriteOn();
        g_Mother.SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
        g_Mother.SetRenderState(D3DRS_FOGCOLOR, scene.camera.fog.packed);
        g_Mother.SetRenderState(D3DRS_FOGSTART, *(DWORD *)&scene.camera.fog.start);
        g_Mother.SetRenderState(D3DRS_FOGEND, *(DWORD *)&scene.camera.fog.end);
        if (!flags.fadingIn || frame >= 34)
        {
            D3DRECT rect;
            rect.x1 = g_Mother.camera[3].viewport.X;
            rect.y1 = g_Mother.camera[3].viewport.Y;
            rect.x2 =
                g_Mother.camera[3].viewport.X + g_Mother.camera[3].viewport.Width;
            rect.y2 =
                g_Mother.camera[3].viewport.Y + g_Mother.camera[3].viewport.Height;
            if (FAILED(
                    g_Mother.GetDevice()->Clear(1,
                                                &rect,
                                                D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER,
                                                scene.camera.fog.packed,
                                                1.f,
                                                0)))
            {
                _RPTF0(_CRT_WARN, "Clear failed\n");
            }
        }
        else
        {
            D3DRECT rect;
            rect.x1 = g_Mother.camera[3].viewport.X;
            rect.y1 = g_Mother.camera[3].viewport.Y;
            rect.x2 =
                g_Mother.camera[3].viewport.X + g_Mother.camera[3].viewport.Width;
            rect.y2 =
                g_Mother.camera[3].viewport.Y + g_Mother.camera[3].viewport.Height;
            g_Mother.GetDevice()->Clear(1,
                                        &rect,
                                        D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER,
                                        0xff000000,
                                        1.f,
                                        0);
        }
    }
    if (flags.fadingIn)
    {
        if (timer.Get() < 30)
        {
            screenNew(SCREEN_FADE_IN, 30, 0, 0, 0, 10);
            flags.visible = 1;
            timer = 1;
        }
        else
        {
            scene.tint.a = 0;
            flags.visible = 0;
        }
    }
    if (scene.tint.a)
    {
        g_Sprt->setColorTint(scene.tint.value);
        scene.tint.a = 0;
    }
    shown = 0;
    culled = 0;
    primitives = 0;
    if (flags.visible)
    {
        g_Mother.setModeFogOn();
        drawLayer(0);
        drawLayer(1);
        drawLayer(2);
        drawLayer(3);
        drawLayer(4);
        drawLayer(5);
        drawLayer(6);
        drawLayer(7);
        g_Sprt->flush();
    }
    g_Sprt->resetDrawTint();
    g_Mother.setZWriteOff();
    g_Mother.SetRenderState(D3DRS_ZFUNC, D3DCMP_ALWAYS);
    return FUNC_NEXT;
}

void BackGroundInf::startFadeIn()
{
    timer = 60;
    flags.fadingIn = 1;
}

void BackGroundInf::startFadeOut()
{
    screenNew(SCREEN_FADE_OUT, 30, 0, 0, 0, 10);
    timer = 30;
    flags.fadingOut = 1;
}

void BackGroundInf::scriptJump(int label)
{
    auto cmd = script;
    while (cmd->time >= 0)
    {
        if (cmd->op == StageCommand::Label && cmd->i[0] == label)
        {
            scene.offset = int((char *)cmd - (char *)script);
            scene.time = ((StageCommand *)((char *)script + scene.offset))->time;
            break;
        }
        cmd = (StageCommand *)((char *)cmd + cmd->length);
    }
}

int BackGroundSceneInf::runScript()
{
    auto cmd = NextRecord(owner->script, offset);
    while (cmd->time <= time.Get())
    {
        switch (cmd->op)
        {
            case StageCommand::Unknown15:
            {
                break;
            }

            case StageCommand::Label:
            {
                break;
            }

            case StageCommand::Stop:
            {
                goto stop;
            }

            case StageCommand::Jump:
            {
                time = cmd->i[1];
                offset = cmd->i[0];
                cmd = NextRecord(owner->script, offset);
                continue;
            }

            case StageCommand::SetEye:
            {
                camera.eyeDelta = camera.eye;
                camera.eye.x = cmd->f[0];
                camera.eye.y = cmd->f[1];
                camera.eye.z = cmd->f[2];
                camera.eyeDelta = camera.eye - camera.eyeDelta;
                break;
            }

            case StageCommand::MoveEye:
            {
                eye.setLength(cmd->i[0]);
                eye.setType(cmd->i[1]);
                eye.setStart(camera.eye);
                eye.setDest({cmd->f[2], cmd->f[3], cmd->f[4]});
                eye.start();
                break;
            }

            case StageCommand::SetDirection:
            {
                camera.direction.x = cmd->f[0];
                camera.direction.y = cmd->f[1];
                camera.direction.z = cmd->f[2];
                break;
            }

            case StageCommand::ChangeDirection:
            {
                direction.setLength(cmd->i[0]);
                direction.setType(cmd->i[1]);
                direction.setStart(camera.direction);
                direction.setDest({cmd->f[2], cmd->f[3], cmd->f[4]});
                direction.start();
                break;
            }

            case StageCommand::SetUp:
            {
                camera.up.x = cmd->f[0];
                camera.up.y = cmd->f[1];
                camera.up.z = cmd->f[2];
                break;
            }

            case StageCommand::ChangeUp:
            {
                up.setLength(cmd->i[0]);
                up.setType(cmd->i[1]);
                up.setStart(camera.up);
                up.setDest({cmd->f[2], cmd->f[3], cmd->f[4]});
                up.start();
                break;
            }

            case StageCommand::SetFov:
            {
                camera.fov = cmd->f[0];
                break;
            }

            case StageCommand::ChangeFov:
            {
                fov.setLength(cmd->i[0]);
                fov.setType(cmd->i[1]);
                fov.setStart(camera.fov);
                fov.setDest(cmd->f[2]);
                fov.start();
                break;
            }

            case StageCommand::SetFog:
            {
                camera.fog.packed = cmd->i[0];
                camera.fog.color[0] = camera.fog.channels[0];
                camera.fog.color[1] = camera.fog.channels[1];
                camera.fog.color[2] = camera.fog.channels[2];
                camera.fog.color[3] = camera.fog.channels[3];
                camera.fog.start = cmd->f[1];
                camera.fog.end = cmd->f[2];
                break;
            }

            case StageCommand::ChangeFog:
            {
                FogInf next(cmd->f[3],
                            cmd->f[4],
                            cmd->bytes[8],
                            cmd->bytes[9],
                            cmd->bytes[10],
                            cmd->bytes[11]);
                setFog(cmd->i[0], cmd->i[1], next);
                break;
            }

            case StageCommand::EyeHermite:
            {
                eye.setLength(cmd->i[0]);
                eye.setType(INTERP_HERMITE);
                eye.setStart(camera.eye);
                eye.setStartSpeed({cmd->f[2], cmd->f[3], cmd->f[4]});
                eye.setDest({cmd->f[5], cmd->f[6], cmd->f[7]});
                eye.setDestSpeed({cmd->f[8], cmd->f[9], cmd->f[10]});
                eye.start();
                break;
            }

            case StageCommand::DirectionHermite:
            {
                direction.setLength(cmd->i[0]);
                direction.setType(INTERP_HERMITE);
                direction.setStart(camera.direction);
                direction.setStartSpeed({cmd->f[2], cmd->f[3], cmd->f[4]});
                direction.setDest({cmd->f[5], cmd->f[6], cmd->f[7]});
                direction.setDestSpeed({cmd->f[8], cmd->f[9], cmd->f[10]});
                direction.start();
                break;
            }

            case StageCommand::SetMotion:
            {
                motion = Motion(cmd->bytes[0]);
                if (!motion)
                {
                    camera.eyeOffset.x = 0;
                    camera.eyeOffset.y = 0;
                    camera.eyeOffset.z = 0;
                }
                if (motion != FadeSlide)
                {
                    motionTime = 0;
                }
                else
                {
                    slideFadeTime = 0;
                }
                if (motion == Roll)
                {
                    motionTime = 512;
                }
                break;
            }

            case StageCommand::ClearColor:
            {
                g_Mother.clearColor = cmd->i[0];
                break;
            }

            case StageCommand::SetSprite:
            {
                if (cmd->i[1] >= 0)
                {
                    sprites[cmd->i[0]].deleteData();
                    owner->group->initSprite(&sprites[cmd->i[0]], cmd->i[1]);
                }
                else if (cmd->i[1] == -2)
                {
                    sprites[cmd->i[0]].Disable();
                }
                else if (cmd->i[1] == -1)
                {
                    sprites[cmd->i[0]].setEraseFlag();
                }
                layers[cmd->i[0]] = cmd->i[2];
                break;
            }

            case StageCommand::SetMesh:
            {
                meshMode = MeshMode(cmd->i[0]);
                for (int i = 0; i < 2; ++i)
                {
                    DELETE_OBJECT(meshes[i]);
                    stateC0[i] = 112;
                    stateC8[i] = 192;
                    stateD0[i] = -1;
                    phaseX[i] = 0;
                    phaseY[i] = 0;
                    meshTimes[i] = 0;
                    g_Sprt->setFieldIndex(i);
                    if (stateC0[i] > 0)
                    {
                        if (meshMode == UpperWave)
                            meshes[i] = NEW_OBJECT(RenderMeshInf, 17, 7, RenderMeshInf::Playfield, i);
                        else
                            meshes[i] = NEW_OBJECT(RenderMeshInf, 17, 17, RenderMeshInf::Playfield, i);
                    }
                }
                break;
            }

            case StageCommand::ClipDistance:
            {
                distance2 = cmd->f[0] * cmd->f[0];
                break;
            }

            case StageCommand::Interrupt:
            {
                owner->sendInterrupt(cmd->i[0] + 7);
                break;
            }

            case StageCommand::PauseRotation:
            {
                g_BackGround->setPauseRotation(cmd->i[0]);
                break;
            }
        }
        offset += cmd->length;
        cmd = NextRecord(owner->script, offset);
    }
    time++;
stop:
    if (direction.length())
    {
        camera.direction = direction.Update();
    }
    if (eye.length())
    {
        camera.eye = eye.Update();
    }
    if (fog.length())
    {
        camera.fog = fog.Update();
    }
    if (up.length())
    {
        camera.up = up.Update();
    }
    if (fov.length())
    {
        camera.fov = fov.Update();
    }

    if (motion)
    {
        switch (motion)
        {
            case Sway:
            {
                float scale = motionTime >= 512 ? 1.0f : motionTime.GetFloat() / 512;
                float angle = normalizeAngle(motionTime.GetFloat() * PI * 2 / 1024);
                camera.eyeOffset.x = sinf(angle) * -10 * scale;
                camera.eyeOffset.z = sinf(normalizeAngle(angle * 2)) * -10 * scale;
                camera.up.x = -sinf(angle) * .01f * scale;
                camera.directionOffset.x = -camera.eyeOffset.x / 2;
                camera.directionOffset.z = -camera.eyeOffset.z / 2;
                motionTime++;
                if (motionTime >= 2048)
                {
                    motionTime = 1024;
                }
                break;
            }
            case Roll:
            {
                float angle =
                    normalizeAngle(motionTime.GetFloat() * PI * 2 / (512.0f * 6));
                camera.up.x = -sinf(angle) * 1;
                camera.up.z = cosf(angle) * 1;
                motionTime++;
                if (motionTime >= 3072)
                {
                    motionTime = 0;
                }
                break;
            }
            case Slide:
            {
                float angle = normalizeAngle((motionTime % 1024) * PI * 2 / 1024);
                float scale = motionTime >= 1024 ? 80.0f : motionTime.GetFloat() * 80 / 1024;
                camera.eyeOffset.x = sinf(angle) * scale;
                camera.eyeOffset.y = 0;
                camera.eyeOffset.z = 0;
                camera.directionOffset.x = -camera.eyeOffset.x / 10;
                motionTime++;
                if (motionTime >= 2048)
                {
                    motionTime = 1024;
                }
                break;
            }
            case Bob:
            {
                float scale = 1;
                float angle = normalizeAngle((motionTime % 1024) * PI * 2 / 1024);
                if (motionTime < 512)
                {
                    scale = motionTime.GetFloat() / 512;
                }
                camera.eyeOffset.z = sinf(angle) * -50 * scale;
                motionTime++;
                if (motionTime >= 2048)
                {
                    motionTime = 1024;
                }
                break;
            }
            case FadeSlide:
            {
                float angle = normalizeAngle((motionTime % 1024) * PI * 2 / 1024);
                float scale =
                    slideFadeTime >= 512 ? 0.0f : (1 - slideFadeTime.GetFloat() / 512) * 80;
                camera.eyeOffset.x = sinf(angle) * scale;
                camera.eyeOffset.y = 0;
                camera.eyeOffset.z = 0;
                camera.directionOffset.x = -camera.eyeOffset.x / 10;
                motionTime++;
                slideFadeTime++;
                if (motionTime >= 2048)
                {
                    motionTime = 1024;
                }
                break;
            }
            case ReverseRoll:
            {
                float angle =
                    normalizeAngle(motionTime.GetFloat() * PI * 2 / (512.0f * 6));
                camera.up.x = -sinf(angle) * 1;
                camera.up.z = -cosf(angle) * 1;
                motionTime++;
                if (motionTime >= 3072)
                {
                    motionTime = 0;
                }
                break;
            }
            case DeepSway:
            {
                float angle = motionTime.GetFloat() * PI * 2 / 2048 - PI;
                camera.eyeOffset.x = sinf(angle) * 70;
                camera.eyeOffset.z = sinf(normalizeAngle(angle * 2)) * 200;
                camera.up.x = -sinf(angle) * .1f;
                motionTime++;
                if (motionTime >= 2048)
                {
                    motionTime = 0;
                }
                break;
            }
            case SideSway:
            {
                float angle = motionTime.GetFloat() * PI * 2 / 1024 - PI;
                camera.eyeOffset.x = sinf(angle) * -50;
                camera.up.x = -sinf(angle) * .1f;
                motionTime++;
                if (motionTime >= 1024)
                {
                    motionTime = 0;
                }
                break;
            }
            case SmallSway:
            {
                float angle = motionTime.GetFloat() * PI * 2 / 512 - PI;
                camera.eyeOffset.x = sinf(angle) * -15;
                camera.up.x = -sinf(angle) * .01f;
                motionTime++;
                if (motionTime >= 512)
                {
                    motionTime = 0;
                }
                break;
            }
            case Orbit:
            {
                float angle = normalizeAngle(motionTime.GetFloat() * PI * 2 / 4800);
                camera.eyeOffset.x = sinf(angle) * 1200;
                camera.eyeOffset.y = -cosf(angle) * 1200;
                camera.eyeOffset.z = cosf(angle) * -40;
                camera.directionOffset.x = sinf(angle) * -512;
                camera.directionOffset.y = -cosf(angle) * -512;
                camera.directionOffset.z = cosf(normalizeAngle(angle * 2)) * 110 + 100;
                motionTime++;
                if (motionTime >= 4800)
                {
                    motionTime = 0;
                }
                break;
            }
            case Drift:
            {
                Radian angle;
                angle = motionTime.GetFloat() * PI * 2 / 800 - PI;
                camera.eyeOffset.x = sinf(angle) * -30;
                camera.eyeOffset.y = sinf(angle) * -15;
                camera.eyeOffset.z = sinf(angle) * -20;
                camera.up.x = -sinf(angle) * .1f;
                motionTime++;
                if (motionTime >= 800)
                {
                    motionTime = 0;
                }
                break;
            }
            case TiltAndRoll:
            {
                Radian angle;
                angle = motionTime.GetFloat() * PI * 2 / 2000;
                if (angle >= PI)
                {
                    angle -= PI * 2;
                }
                camera.eyeOffset.x = sinf(angle) * 5;
                camera.eyeOffset.y = sinf(angle) * -15;
                camera.up.x = -sinf(angle) * 1;
                camera.up.y = cosf(angle) * 1;
                motionTime++;
                if (motionTime >= 2000)
                {
                    motionTime = 0;
                }
                break;
            }
        }
    }
    return 0;
}
