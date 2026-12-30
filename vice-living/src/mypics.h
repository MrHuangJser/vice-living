// mypics.h (v1.28): your own pictures on the wall. Any picture in ViceLiving\my-pictures\ gets a painting or a photo frame of the shop whose
// shape fits it; ViceLivingPictures.dll gives them to the game while it starts (pictures\own.inc) and writes down which went where
// (places.txt). Here: their department in the shop, their page in the phone.
#pragma once
#include <string>
#include <vector>

namespace mypics {
struct Shown { std::string model, file, name; float w, h; };
const std::vector<Shown>& load();                 // reads the lists again: what hangs in which frame
bool has(const std::string& model);
float shape(const std::string& model);            // its width by its height; 0: none of yours
std::string another(const std::string& model);    // the picture in the next free frame of about its shape, from the next start on
std::string open();                               // the folder, on the PC's desktop
std::string phoneJson();
}  // namespace mypics
