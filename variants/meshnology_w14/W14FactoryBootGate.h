#pragma once

/**
 * Early boot gate: if USER (GPIO38, active-low) is held ~1s at power-on,
 * switch boot partition to factory (ota_1) and restart. Normal boots skip
 * within ~50ms.
 */
void w14FactoryBootGate();
