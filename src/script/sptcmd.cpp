#include "core/stdafx.h"
#include "sptcmd.h"
#include "../core/main.h"
#include "../core/memory.h"
#include "../core/random.h"
#include "../core/angle.h"
#include <algorithm>
#include <cstring>

int *SptStackInf::data(int offset)
{
    if (values.size() < unsigned(offset/4+1))
        values.resize(offset/4+1);
    return &values[offset/4];
}

int *SptStackInf::dataLocal(int offset)
{
    if (values.size() < unsigned((base+offset)/4+1))
        values.resize((base+offset)/4+1);
    return &values[(base+offset)/4];
}

int SptStackInf::push(int size, const void *data, char type)
{
    if (values.size() < unsigned((top+size+4)/4))
        values.resize((top+size+4)/4);
    if (type) {
        values[top/4] = type;
        top += 4;
    }
    if (size == 4)
        values[top/4] = *(const int *)data;
    else
        std::memcpy(&values[top/4],data,size);
    top += size;
    return 0;
}

int SptStackInf::pop(int size, void *data, char type)
{
    top -= size;
    if (size == 4)
        *(int *)data = values[top/4];
    else
        std::memcpy(data,&values[top/4],size);
    if (type) {
        top -= 4;
        switch (values[top/4]) {
        case 'f':
            if (type == 'i')
                *(int *)data = int(*(float *)data);
            break;
        case 'i':
            if (type == 'f')
                *(float *)data = float(*(int *)data);
            break;
        }
    }
    return 0;
}

int *SptBaseInf::findInt(int index)
{
    auto cmd = getOp();
    if (cmd->variables & (1<<index)) {
        if (cmd->i[index] >= 0)
            return stack.dataLocal(cmd->i[index]);
        else
            return owner->findIntVar(cmd->i[index]);
    }
    return nullptr;
}

float *SptBaseInf::findFloat(int index)
{
    auto cmd = getOp();
    if (cmd->variables & (1<<index)) {
        if (cmd->f[index] >= 0)
            return (float *)stack.dataLocal(int(cmd->f[index]));
        else
            return owner->findFloatVar(int(cmd->f[index]));
    }
    return nullptr;
}

float *SptBaseInf::findFloat(SptCommandInf *cmd, int base, int index)
{
    if (cmd->variables & (1<<index)) {
        if (cmd->f[index] >= 0)
            return (float *)stack.data(base+int(cmd->f[index]));
        else
            return owner->findFloatVar(int(cmd->f[index]));
    }
    return nullptr;
}

int SptBaseInf::getValueI(int index)
{
    auto cmd = getOp();
    if (cmd->variables & (1<<index)) {
        if (cmd->i[index] >= 0)
            return *stack.dataLocal(cmd->i[index]);
        else if (cmd->i[index] >= -100) {
            stack.read(cmd->i[index]*8,&index,'i');
            return index;
        }
        else
            return owner->getValueInt(cmd->i[index]);
    }
    else
        return cmd->i[index];
}

int SptBaseInf::getValueI(int index, int value)
{
    auto cmd = getOp();
    if (cmd->variables & (1<<index)) {
        if (value >= 0)
            return *stack.dataLocal(value);
        else if (value >= -100) {
            stack.read(value*8,&value,'i');
            return value;
        }
        else
            return owner->getValueInt(value);
    }
    else
        return value;
}

int SptBaseInf::getValueIPop(int index)
{
    auto cmd = getOp();
    if (cmd->variables & (1<<index)) {
        if (cmd->i[index] >= 0)
            return *stack.dataLocal(cmd->i[index]);
        else if (cmd->i[index] >= -100) {
            stack.pop(4,&index,'i');
            return index;
        }
        else
            return owner->getValueInt(cmd->i[index]);
    }
    else
        return cmd->i[index];
}

int SptBaseInf::getValueIPop(int index, int value)
{
    auto cmd = getOp();
    if (cmd->variables & (1<<index)) {
        if (value >= 0)
            return *stack.dataLocal(value);
        else if (value >= -100) {
            stack.pop(4,&value,'i');
            return value;
        }
        else
            return owner->getValueInt(value);
    }
    else
        return value;
}

float SptBaseInf::getValueF(int index)
{
    auto cmd = getOp();
    if (cmd->variables & (1<<index)) {
        if (cmd->f[index] >= 0)
            return *(float *)stack.dataLocal(int(cmd->f[index]));
        else if (cmd->f[index] <= -1 && cmd->f[index] >= -100) {
            float value;
            stack.read(int(cmd->f[index]*8),&value,'f');
            return value;
        }
        else
            return owner->getValueFloat(int(cmd->f[index]));
    }
    else
        return cmd->f[index];
}

float SptBaseInf::getValueF(int index, float value)
{
    auto cmd = getOp();
    if (cmd->variables & (1<<index)) {
        if (value >= 0)
            return *(float *)stack.dataLocal(int(value));
        else if (value <= -1 && value >= -100) {
            stack.read(int(value*8),&value,'f');
            return value;
        }
        else
            return owner->getValueFloat(int(value));
    }
    else
        return value;
}

float SptBaseInf::getValueFPop(int index)
{
    auto cmd = getOp();
    if (cmd->variables & (1<<index)) {
        if (cmd->f[index] >= 0)
            return *(float *)stack.dataLocal(int(cmd->f[index]));
        else if (cmd->f[index] <= -1 && cmd->f[index] >= -100) {
            float value;
            stack.pop(4,&value,'f');
            return value;
        }
        else
            return owner->getValueFloat(int(cmd->f[index]));
    }
    else
        return cmd->f[index];
}

float SptBaseInf::getValueFPop(int index, float value)
{
    auto cmd = getOp();
    if (cmd->variables & (1<<index)) {
        if (value >= 0)
            return *(float *)stack.dataLocal(int(value));
        else if (value <= -1 && value >= -100) {
            stack.pop(4,&value,'f');
            return value;
        }
        else
            return owner->getValueFloat(int(value));
    }
    else
        return value;
}

int SptBaseInf::runSub(SptBaseInf *target, int first, int name)
{
    auto cmd = getOp();
    int offset = cmd->i[0]+first*4+4;
    int saved = 0;
    int oldTop = target->stack.GetTop();
    int dest = oldTop + 16;
    if (!oldTop) {
        target->stack.push(4,&saved);
        dest = 20;
    }
    for (int i = first+1; i < cmd->arguments; ++i, offset += 8, dest += 4) {
        if (cmd->text[offset] == 'f' || cmd->text[offset] == 'g') {
            float v = getValueFPop(i,cmd->f[(offset+4)/sizeof(float)]);
            if (cmd->text[offset+1] == 'f')
                *(float *)target->stack.data(dest) = v;
            else
                *target->stack.data(dest) = int(v);
        } else {
            int v = getValueIPop(i,cmd->i[(offset+4)/sizeof(int)]);
            if (cmd->text[offset+1] == 'f')
                *(float *)target->stack.data(dest) = float(v);
            else
                *target->stack.data(dest) = v;
        }
    }
    dest = target->stack.GetTop();
    if (oldTop) {
        target->stack.pop(4,&saved);
        target->stack.SetTop(oldTop);
        *target->stack.data(oldTop-4) = saved;
    }
    else
        target->stack.SetTop(4);
    target->stack.push(4,&dest);
    if (oldTop) {
        target->stack.push(4,&time);
        target->stack.push(4,&pc.offset);
        target->stack.push(4,&pc.sub);
    } else {
        int end = -1;
        target->stack.push(4,&end);
        target->stack.push(4,&end);
        target->stack.push(4,&end);
    }
    auto previous = owner->current;
    owner->current = target;
    if (owner->GetResource()->CheckAndStart(owner,&cmd->text[4+name*4])) {
        DebugPrint(" error : 未定義の関数名 %s\n",&cmd->text[4+name*4]);
        pc.offset = -1;
        pc.sub = -1;
        return -1;
    }
    owner->current = previous;
    return 0;
}

int SptBaseInf::Run(float delta)
{
    if (pc.offset == -1)
        return -1;
    if (pc.sub == -1)
        return -1;
    auto cmd = getOp();
    while (time >= cmd->time) {
        if (!(cmd->mask & mask))
            goto next;
        switch (cmd->code) {
        case 0:
            break;
        case 1:
            goto finish;
        case 10:
        {
            stack.endFrame();
            if (!stack.GetTop()) {
                goto finish;
            }
            stack.pop(4,&pc.sub);
            stack.pop(4,&pc.offset);
            stack.pop(4,&time);
            {
                int top;
                stack.pop(4,&top);
                stack.SetTop(top);
            }
            cmd = getOp();
            if (pc.offset < 0) {
                goto finish;
            }
            break;
        }
        case 15:
            owner->StartThread(-1,0);
            goto next;
        case 21:
            owner->abortThreads();
            goto next;
        case 16:
            owner->StartThread(getValueIPop(1,cmd->i[(cmd->i[0]+4)/sizeof(int)]),1);
            goto next;
        case 17:
        {
            auto item = owner->getThread(getValueI(0));
            if (item)
                item->getData()->pc.offset = -1;
            break;
        }
        case 18:
        {
            auto item = owner->getThread(getValueI(0));
            if (item)
                item->getData()->flags.paused = 1;
            break;
        }
        case 19:
        {
            auto item = owner->getThread(getValueI(0));
            if (item)
                item->getData()->flags.paused = 0;
            break;
        }
        case 20:
        {
            auto item = owner->getThread(getValueI(0));
            if (item)
                item->getData()->state2c = getValueI(1);
            break;
        }
        case 11:
            cmd->discard = 0;
            if (runSub(this,0,0)) {
                goto finish;
            }
            cmd = getOp();
            continue;
        case 22:
            break;
        case 14:
        {
            int condition;
            stack.pop(4,&condition,'i');
            if (condition) {
                goto jump;
            }
            break;
        }
        case 13:
        {
            int condition;
            stack.pop(4,&condition,'i');
            if (condition)
                break;
        }
        [[fallthrough]];
        case 12:
jump:
            time = float(cmd->i[1]);
            pc.offset += cmd->i[0];
            cmd = (SptCommandInf *)((char *)cmd+cmd->i[0]);
            continue;
        case 23:
            time -= getValueI(0);
            break;
        case 24:
            time -= getValueF(0);
            break;
        case 40:
            stack.startFrame(getValueI(0));
            break;
        case 41:
            stack.endFrame();
            break;
// Stack operators consume arguments themselves and skip the normal discard.
        case 42:
        {
            int value = getValueIPop(0);
            stack.push(4,&value,'i');
            goto next;
        }
        case 44:
        {
            float value = getValueFPop(0);
            stack.push(4,&value,'f');
            goto next;
        }
        case 43:
            stack.pop(4,findInt(0),'i');
            goto next;
        case 45:
            stack.pop(4,findFloat(0),'f');
            goto next;

        case 50:
        {
            int value;
            int operand;
            stack.pop(4,&operand,'i');
            stack.pop(4,&value,'i');
            value += operand;
            stack.push(4,&value,'i');
            cmd->discard = 0;
            goto next;
            break;
        }
        case 52:
        {
            int value;
            int operand;
            stack.pop(4,&operand,'i');
            stack.pop(4,&value,'i');
            value -= operand;
            stack.push(4,&value,'i');
            cmd->discard = 0;
            goto next;
            break;
        }
        case 54:
        {
            int value;
            int operand;
            stack.pop(4,&operand,'i');
            stack.pop(4,&value,'i');
            value *= operand;
            stack.push(4,&value,'i');
            cmd->discard = 0;
            goto next;
            break;
        }
        case 56:
        {
            int value;
            int operand;
            stack.pop(4,&operand,'i');
            stack.pop(4,&value,'i');
            value /= operand;
            stack.push(4,&value,'i');
            cmd->discard = 0;
            goto next;
            break;
        }
        case 58:
        {
            int value;
            int operand;
            stack.pop(4,&operand,'i');
            stack.pop(4,&value,'i');
            value %= operand;
            stack.push(4,&value,'i');
            cmd->discard = 0;
            goto next;
            break;
        }
        case 51:
        {
            float value;
            float operand;
            stack.pop(4,&operand,'f');
            stack.pop(4,&value,'f');
            value += operand;
            stack.push(4,&value,'f');
            cmd->discard = 0;
            goto next;
            break;
        }
        case 53:
        {
            float value;
            float operand;
            stack.pop(4,&operand,'f');
            stack.pop(4,&value,'f');
            value -= operand;
            stack.push(4,&value,'f');
            cmd->discard = 0;
            goto next;
            break;
        }
        case 55:
        {
            float value;
            float operand;
            stack.pop(4,&operand,'f');
            stack.pop(4,&value,'f');
            value *= operand;
            stack.push(4,&value,'f');
            cmd->discard = 0;
            goto next;
            break;
        }
        case 57:
        {
            float value;
            float operand;
            stack.pop(4,&operand,'f');
            stack.pop(4,&value,'f');
            value /= operand;
            stack.push(4,&value,'f');
            cmd->discard = 0;
            goto next;
        }
            break;

        case 59:
        {
            int a, b;
            stack.pop(4,&b,'i');
            stack.pop(4,&a,'i');
            int result = a == b ? 1 : 0;
            stack.push(4,&result,'i');
            goto next;
            break;
        }
        case 61:
        {
            int a, b;
            stack.pop(4,&b,'i');
            stack.pop(4,&a,'i');
            int result = a != b ? 1 : 0;
            stack.push(4,&result,'i');
            goto next;
            break;
        }
        case 63:
        {
            int a, b;
            stack.pop(4,&b,'i');
            stack.pop(4,&a,'i');
            int result = a < b ? 1 : 0;
            stack.push(4,&result,'i');
            goto next;
            break;
        }
        case 65:
        {
            int a, b;
            stack.pop(4,&b,'i');
            stack.pop(4,&a,'i');
            int result = a <= b ? 1 : 0;
            stack.push(4,&result,'i');
            goto next;
            break;
        }
        case 67:
        {
            int a, b;
            stack.pop(4,&b,'i');
            stack.pop(4,&a,'i');
            int result = a > b ? 1 : 0;
            stack.push(4,&result,'i');
            goto next;
            break;
        }
        case 69:
        {
            int a, b;
            stack.pop(4,&b,'i');
            stack.pop(4,&a,'i');
            int result = a >= b ? 1 : 0;
            stack.push(4,&result,'i');
            goto next;
            break;
        }
        case 71:
        {
            int a;
            stack.pop(4,&a,'i');
            int result = !a ? 1 : 0;
            stack.push(4,&result,'i');
            goto next;
            break;
        }
        case 60:
        {
            float a, b;
            stack.pop(4,&b,'f');
            stack.pop(4,&a,'f');
            int result = a == b ? 1 : 0;
            stack.push(4,&result,'i');
            goto next;
            break;
        }
        case 62:
        {
            float a, b;
            stack.pop(4,&b,'f');
            stack.pop(4,&a,'f');
            int result = a != b ? 1 : 0;
            stack.push(4,&result,'i');
            goto next;
            break;
        }
        case 64:
        {
            float a, b;
            stack.pop(4,&b,'f');
            stack.pop(4,&a,'f');
            int result = a < b ? 1 : 0;
            stack.push(4,&result,'i');
            goto next;
            break;
        }
        case 66:
        {
            float a, b;
            stack.pop(4,&b,'f');
            stack.pop(4,&a,'f');
            int result = a <= b ? 1 : 0;
            stack.push(4,&result,'i');
            goto next;
            break;
        }
        case 68:
        {
            float a, b;
            stack.pop(4,&b,'f');
            stack.pop(4,&a,'f');
            int result = a > b ? 1 : 0;
            stack.push(4,&result,'i');
            goto next;
            break;
        }
        case 70:
        {
            float a, b;
            stack.pop(4,&b,'f');
            stack.pop(4,&a,'f');
            int result = a >= b ? 1 : 0;
            stack.push(4,&result,'i');
            goto next;
            break;
        }
        case 72:
        {
            float a;
            stack.pop(4,&a,'f');
            int result = !a ? 1 : 0;
            stack.push(4,&result,'i');
            goto next;
            break;
        }
        case 73:
        {
            int a, b;
            stack.pop(4,&b,'i');
            stack.pop(4,&a,'i');
            int result = a || b ? 1 : 0;
            stack.push(4,&result,'i');
            goto next;
            break;
        }
        case 74:
        {
            int a, b;
            stack.pop(4,&b,'i');
            stack.pop(4,&a,'i');
            int result = a && b ? 1 : 0;
            stack.push(4,&result,'i');
            goto next;
            break;
        }
        case 75:
        {
            int a, b;
            stack.pop(4,&b,'i');
            stack.pop(4,&a,'i');
            int result = a ^ b;
            stack.push(4,&result,'i');
            goto next;
            break;
        }
        case 76:
        {
            int a, b;
            stack.pop(4,&b,'i');
            stack.pop(4,&a,'i');
            int result = a | b;
            stack.push(4,&result,'i');
            goto next;
            break;
        }
        case 77:
        {
            int a, b;
            stack.pop(4,&b,'i');
            stack.pop(4,&a,'i');
            int result = a & b;
            stack.push(4,&result,'i');
            goto next;
            break;
        }
        case 83:
        {
            int value;
            stack.pop(4,&value,'i');
            value = -value;
            stack.push(4,&value,'i');
            goto next;
            break;
        }
        case 84:
        {
            float value;
            stack.pop(4,&value,'f');
            value = -value;
            stack.push(4,&value,'f');
            goto next;
            break;
        }
        case 78:
        {
            int value = getValueI(0);
            *findInt(0) = value-1;
            stack.push(4,&value,'i');
            goto next;
            break;
        }
        case 79:
        {
            float result, value;
            stack.pop(4,&value,'f');
            result = sinf(value);
            stack.push(4,&result,'f');
            goto next;
        }
        case 88:
        {
            float result, value;
            stack.pop(4,&value,'f');
            result = sqrtf(value);
            stack.push(4,&result,'f');
            goto next;
        }
        case 80:
        {
            float result, value;
            stack.pop(4,&value,'f');
            result = cosf(value);
            stack.push(4,&result,'f');
            goto next;
        }
        case 81:
        {
            FVector v;
            float angle = normalizeAngle(getValueF(2));
            float length = getValueF(3);
            setSpeedXY(v,angle,length);
            *findFloat(0) = v.x;
            *findFloat(1) = v.y;
            break;
        }
        case 85:
        {
            float x = getValueF(1);
            float y = getValueF(2);
            *findFloat(0) = x*x + y*y;
            break;
        }
        case 86:
        {
            float x = getValueF(1);
            float y = getValueF(2);
            *findFloat(0) = sqrtf(x*x + y*y);
            break;
        }
        case 82:
            *findFloat(0) = normalizeAngle(getValueF(0));
            break;
        case 87:
        {
            float x1 = getValueF(1);
            float y1 = getValueF(2);
            float x2 = getValueF(3);
            float y2 = getValueF(4);
            *findFloat(0) = atan2f(y2-y1,x2-x1);
            break;
        }
        case 89:
        {
            float a = getValueF(1);
            float b = getValueF(2);
            *findFloat(0) = subAngle(b,a);
            break;
        }
        case 90:
        {
            FVector pos, rotated;
            pos.x = getValueF(2);
            pos.y = getValueF(3);
            float angle = getValueF(4);
            rotatePointXY(rotated,pos,normalizeAngle(angle));
            *findFloat(0) = rotated.x;
            *findFloat(1) = rotated.y;
            break;
        }
        case 91:
        {
            int index = getValueI(0);
            if (interpolations.size() < unsigned(index+1))
                interpolations.resize(index+1);
            if (getValueI(2) <= 0) {
                interpolations[index].change.Init();
                if (interpolations.size() == unsigned(index+1))
                    interpolations.pop_back();
            } else {
                interpolations[index].pc = pc;
                interpolations[index].change.Update();
                interpolations[index].change.setLength(getValueI(2));
                interpolations[index].change.setType(getValueI(3));
                float from = getValueF(4);
                float to = getValueF(5);
                interpolations[index].change.setStart(from);
                interpolations[index].change.setDest(to);
                *findFloat(1) = from;
                from = 0;
                to = 0;
                interpolations[index].change.setStartSpeed(from);
                interpolations[index].change.setDestSpeed(to);
                interpolations[index].change.start();
                interpolations[index].base = stack.GetBase();
            }
            break;
        }
        case 92:
        {
            int index = getValueI(0);
            if (interpolations.size() < unsigned(index+1))
                interpolations.resize(index+1);
            interpolations[index].pc = pc;
            interpolations[index].change.Update();
            interpolations[index].change.setLength(getValueI(2));
            interpolations[index].change.setType(getValueI(3));
            float from = getValueF(4);
            float to = getValueF(5);
            interpolations[index].change.setStart(from);
            interpolations[index].change.setDest(to);
            *findFloat(1) = from;
            from = getValueF(6);
            to = getValueF(7);
            interpolations[index].change.setStartSpeed(from);
            interpolations[index].change.setDestSpeed(to);
            interpolations[index].change.start();
            interpolations[index].base = stack.GetBase();
            break;
        }
        case 93:
        {
            FVector v;
            float start = getValueF(2);
            setSpeedXY(v,g_GameRandom.GetRandAngle(),(getValueF(3)-start)*g_GameRandom.GetRandSigned()+start);
            *findFloat(0) = v.x;
            *findFloat(1) = v.y;
            break;
        }
        case 94:
        {
            FVector pos, rotated;
            float angle = getValueF(2);
            float axis = getValueF(4);
            setSpeedXY(pos,normalizeAngle(angle-axis),getValueF(3));
            pos.x *= getValueF(5);
            rotatePointXY(rotated,pos,axis);
            rotated.z = 0;
            *findFloat(0) = rotated.x;
            *findFloat(1) = rotated.y;
            break;
        }
        case 95:
        {
            Radian angle(getValueF(1));
            Radian axis(getValueF(2));
            *findFloat(0) = float(axis)*2-float(angle);
            break;
        }
        case 96:
        {
            Radian a(getValueF(1));
            *findFloat(0) = a > -PI/2 && a > PI/2 ? 1.f : -1.f;
            break;
        }
        case 97:
        {
            Radian a(getValueF(1));
            *findFloat(0) = a < 0 ? -1.f : 1.f;
            break;
        }
        case 46:
            *findInt(0) = getValueI(2+getValueI(1)*2);
            break;
        case 47:
            *findFloat(0) = getValueF(2+getValueI(1)*2);
            break;
        case 30:
            break;
        case 31:
            break;
        default:
            switch (owner->Exec()) {
            case 0:
                goto popArgs;
            case -1:
                goto update;
            case 1:
                continue;
            }
        }

popArgs:
        if (cmd->discard)
            stack.SetTop(stack.GetTop()-cmd->discard);
next:
        pc.offset += cmd->length;
        cmd = (SptCommandInf *)((char *)cmd+cmd->length);
    }
    time += delta;
update:
    for (auto &item : interpolations) {
        if (item.change.length()) {
            auto source = owner->resource->getCommand(item.pc.sub,item.pc.offset);
            *findFloat(source,item.base,1) = item.change.Update();
        }
    }
    return 0;
finish:
    pc.offset = -1;
    pc.sub = -1;
    return -1;
}

int SptInf::Run(float delta)
{
    int first = 1;
    auto item = &threads;
    while (item) {
        auto next = item->Next();
        current = item->getData();
        if (first) {
            if (current->Run(delta))
                return -1;
            first = 0;
        } else {
            if (current->Run(delta)) {
                g_Memory->debug_delete_object(current);
                item->Cut();
                g_Memory->debug_delete_object(item);
            }
        }
        item = next;
    }
    current = &main;
    return 0;
}

void SptInf::abortThreads()
{
    auto item = threads.Next();
    while (item) {
        auto next = item->Next();
        item->getData()->pc.offset = -1;
        item->getData()->pc.sub = -1;
        item = next;
    }
}

LinkInf<SptBaseInf *> *SptInf::getThread(int id)
{
    auto item = &threads;
    while (item) {
        auto next = item->Next();
        if (item->getData()->threadID == id)
            return item;
        item = next;
    }
    return nullptr;
}

int SptInf::StartThread(int id, int first)
{
    auto script = NEW_OBJECT(SptBaseInf);
    auto item = NEW_OBJECT(LinkInf<SptBaseInf*>);
    script->owner = this;
    script->time = 0;
    script->pc.offset = -1;
    script->pc.sub = -1;
    script->threadID = id;
    script->mask = current->mask;
    item->InitData(script);
    threads.InsertAfter(item);
    int result = current->runSub(script,first,0);
    return result;
}
