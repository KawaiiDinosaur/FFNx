/****************************************************************************/
//    This file is part of FFNx                                             //
//                                                                          //
//    FFNx is free software: you can redistribute it and/or modify          //
//    it under the terms of the GNU General Public License as published by  //
//    the Free Software Foundation, either version 3 of the License         //
//                                                                          //
//    FFNx is distributed in the hope that it will be useful,               //
//    but WITHOUT ANY WARRANTY; without even the implied warranty of        //
//    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the         //
//    GNU General Public License for more details.                          //
/****************************************************************************/

#pragma once

#include <stdint.h>

namespace ff7::battle
{
// Shows each battle pose for several frames, so that original 15 FPS animations keep their speed at 30/60 FPS.
//
// The game advances the pose on the first frame of each hold. The "animation ended" flag raised by that update is
// withheld until the last frame of the hold, otherwise the animation script would continue too early.
struct PoseHold
{
    uint8_t phase = 0;
    bool ended = false;
    bool updated = false;
    const void *model = nullptr;
    uint16_t animation = 0;

    void restart()
    {
        phase = 0;
        ended = false;
    }

    // Regular update, once per frame. elapsed is the number of frames counted by the game since the previous call.
    template <typename Update> void tick(int holdFrames, const void *currentModel, uint16_t currentAnimation, uint8_t &endFlag, uint8_t &poseCounter, int elapsed, Update update)
    {
        // Never keep drawing a pose index that belongs to another model or animation
        if (currentModel != model || currentAnimation != animation)
        {
            restart();
            model = currentModel;
            animation = currentAnimation;
        }

        updated = phase == 0;
        if (updated)
        {
            update();
            ended = endFlag != 0;
            endFlag = 0;
        }
        else
        {
            // Scripts use this counter to start an animation from the pose reached by the previous one
            poseCounter = poseCounter > elapsed ? poseCounter - elapsed : 0;
        }

        if (++phase >= holdFrames)
        {
            phase = 0;
            endFlag = ended;
        }
    }

    // Second update in the same frame (haste)
    template <typename Update> void repeat(uint8_t &endFlag, Update update)
    {
        if (!updated)
            return;

        update();
        // The game clamps the pose at the end instead of wrapping, so this update raises the flag again if the first one did
        ended = endFlag != 0;
        // Without a hold, tick() has already completed the cycle and the flag must stay visible to the script
        if (phase != 0)
            endFlag = 0;
    }
};
} // namespace ff7::battle
