#pragma once

#include "Templates/SharedPointer.h"

class AMechanicsHW1Character;
class SWidget;
class UTorchComponent;

TSharedRef<SWidget> MakeNightStatusDisplay(AMechanicsHW1Character& Player, UTorchComponent& Torch);
