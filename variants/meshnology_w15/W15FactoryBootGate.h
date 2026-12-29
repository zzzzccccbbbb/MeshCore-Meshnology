#pragma once

/**
 * Early boot gate: if factory strap (GPIO47) is pulled LOW at power-on
 * (internal pull-up when floating), switch boot partition to factory (ota_1)
 * and restart. Floating/HIGH continues MeshCore within ~50ms.
 */
void w15FactoryBootGate();
