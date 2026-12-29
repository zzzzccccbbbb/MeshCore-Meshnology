#pragma once

/**
 * Early boot gate: if OK (GPIO15, active-low) is held ~1s at power-on,
 * switch boot partition to factory (ota_1) and restart.
 * Normal boots (key released) skip within ~50ms.
 */
void w10FactoryBootGate();
