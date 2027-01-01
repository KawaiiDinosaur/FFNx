// Aperture grille CRT effect
//
// SPDX-License-Identifier: MIT
//
// Copyright (c) 2026 KawaiiDinosaur
//
// Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated
// documentation files (the "Software"), to deal in the Software without restriction, including without limitation the
// rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit
// persons to whom the Software is furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all copies or substantial portions of the
// Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE
// WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
// COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR
// OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
//
// This file does not depend on any other. Before including it, define CRT_SAMPLE(uv): the gamma encoded color (vec3) of
// the picture at uv, where (0, 0) and (1, 1) are its corners. For HLSL, define the GLSL names of types and functions.
//
// CRT_SAMPLE is also called with positions slightly outside of the picture, so it must clamp them to the border. Use
// nearest filtering when the picture has the original resolution, or the neighbor lines get mixed before the scanlines
// are drawn. Use linear filtering when its resolution is higher.

// Strength of the red, green and blue stripes, from 0 to 1
#ifndef CRT_GRILLE
#define CRT_GRILLE 0.5
#endif

// Strength of the scanlines, from 0 to 1
#ifndef CRT_SCANLINES
#define CRT_SCANLINES 0.85
#endif

// Horizontal size of the beam, in pixels of the original picture
#ifndef CRT_SOFTNESS
#define CRT_SOFTNESS 0.2
#endif

vec3 CRTVec3(float value)
{
    return vec3(value, value, value);
}

vec3 CRTToLight(vec3 color)
{
    return pow(clamp(color, 0.0, 1.0), CRTVec3(2.4));
}

vec3 CRTToSignal(vec3 light, float maxLight)
{
    return pow(clamp(light, 0.0, maxLight), CRTVec3(1.0 / 2.4));
}

// Light sent by one scanline at a horizontal position. Pictures of higher resolution are averaged over the line.
vec3 CRTScanline(float scanline, float x, vec2 resolution)
{
    vec3 sum = CRTVec3(0.0);
    float total = 0.0;
    for (int i = -2; i <= 2; i++)
    {
        float offset = float(i) * CRT_SOFTNESS * 1.1;
        float weight = exp(-0.605 * float(i * i)); // Gaussian with a deviation of CRT_SOFTNESS
        for (int j = 0; j < 3; j++)
        {
            vec2 position = vec2(x + offset, scanline + (float(j) + 0.5) / 3.0) / resolution;
            sum += CRTToLight(CRT_SAMPLE(position)) * weight;
        }
        total += weight * 3.0;
    }
    return sum / total;
}

// Spreads a scanline vertically. Brighter beams are wider, so bright lines merge and dark lines stay apart.
// widest: size of the brightest beam.
vec3 CRTBeam(vec3 light, float offset, float widest)
{
    vec3 size = mix(CRTVec3(0.21), CRTVec3(widest), pow(light, CRTVec3(0.6)));
    return light * exp(-0.5 * offset * offset / (size * size)) / (size * 2.5066);
}

// Vertical phosphor stripes with dark gaps, averaged over the output pixel. The mean of each color is 1.
vec3 CRTGrille(float x, float pitch)
{
    vec3 stripes = CRTVec3(0.0);
    for (int i = 0; i < 4; i++)
    {
        float phase = (x + (float(i) - 1.5) / 4.0) / pitch;
        vec3 offset = abs(fract(CRTVec3(phase + 0.5) - vec3(1.0, 3.0, 5.0) / 6.0) - CRTVec3(0.5));
        stripes += CRTVec3(1.0) - smoothstep(CRTVec3(0.105), CRTVec3(0.185), offset);
    }
    return stripes / (4.0 * 0.29);
}

// uv: position in the picture, from 0 to 1
// outputX: horizontal position on the screen, in output pixels
// outputHeight: height of the picture on the screen, in output pixels
// resolution: pixels per line and number of lines of the original picture
// maxLight: light of the brightest color the screen can show, where white is 1. Use 1 for SDR. In HDR, a higher value
//           keeps the stripes and the scanlines visible on bright colors, and the result can be greater than 1.
// Returns a gamma encoded color, also in HDR. Convert it to linear light before encoding it for an HDR output.
vec3 CRTEffect(vec2 uv, float outputX, float outputHeight, vec2 resolution, float maxLight)
{
    vec2 position = uv * resolution;
    float scanline = floor(position.y);
    // A narrow beam needs more light than white to keep the brightness, so bright lines only stay apart when there is room
    float widest = mix(0.42, 0.34, clamp((maxLight - 1.0) / 1.25, 0.0, 1.0));
    vec3 beams = CRTVec3(0.0);
    vec3 smoothed = CRTVec3(0.0);
    for (int i = -1; i <= 1; i++)
    {
        vec3 scanlineLight = CRTScanline(scanline + float(i), position.x, resolution);
        float offset = position.y - (scanline + float(i) + 0.5);
        beams += CRTBeam(scanlineLight, offset, widest);
        smoothed += scanlineLight * max(0.0, 1.0 - abs(offset));
    }
    vec3 light = mix(smoothed, beams, CRT_SCANLINES);

    // About 480 groups of stripes fit in a 4:3 screen. A group always takes whole pixels, to keep the pattern even.
    float pitch = max(3.0, floor(outputHeight / 360.0 + 0.5));
    vec3 grille = CRTGrille(outputX, pitch);

    // The stripes never cost brightness: where they would clip, they get weaker instead. All colors share the same
    // strength, or the weakest one would draw visible lines over the others.
    float peak = CRTGrille(pitch / 6.0, pitch).r;
    float brightest = max(max(light.r, light.g), max(light.b, 0.001));
    float room = max(maxLight / brightest - 1.0, 0.0) / (peak - 1.0);
    float cubes = CRT_GRILLE * CRT_GRILLE * CRT_GRILLE + room * room * room;
    float strength = CRT_GRILLE * room / pow(max(cubes, 0.000001), 1.0 / 3.0);

    return CRTToSignal(light * mix(CRTVec3(1.0), grille, strength), maxLight);
}
