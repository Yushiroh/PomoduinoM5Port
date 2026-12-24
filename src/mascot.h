// Pom, the tomato who works, rests and celebrates with you. Drawn for this app.
// A pose is a handful of numbers (squash, lean, hands, face), so every move is a glide from one pose to the next.
#pragma once
#include "px.h"

enum class Eyes : uint8_t { Open, Wide, Shut, Happy, Sleep, Focus };
enum class Mouth : uint8_t { Smile, Open, Small, Flat, Wavy, Sip, Yawn };

struct Pose {
  float x = 0, y = 0;                    // where the feet stand
  float wide = 1, tall = 1, lean = 0, hop = 0;
  float lx = -24, ly = 6, rx = 24, ry = 6;   // hands, from the middle of the body
  float footL = 0, footR = 0;            // lifted feet
  float leaf = 0;                        // -1 leaves hang, 1 leaves up
  float lookX = 0, lookY = 0;
  float worry = 0;                       // 0..1 raised brows
  Eyes eyes = Eyes::Open;
  Mouth mouth = Mouth::Smile;
  bool cap = false, feet = true, blush = true;

  void follow(const Pose &to, float k);  // move the numbers a part of the way; the face changes at once
  float midY() const;                    // middle of the body
};

const float POM_RX = 22, POM_RY = 18;

void drawPom(Px &p, const Pose &s);      // body and face
void drawArms(Px &p, const Pose &s);     // arms and hands, drawn after what stands in front of the body
