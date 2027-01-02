#pragma once

namespace minimap {
class EntityProperties;
struct Scene;
struct View;
}

// Game/Paint only. The caller supplies the validated entity list and the
// engine player count clamped to [1, 64]. No entity pointers survive a tick.
namespace enemy_scan {
void Reset();
bool DiscoveryDue(unsigned now);
void Tick(unsigned now, const minimap::View& view, int maxClients, void* entities,
          minimap::EntityProperties& properties);
void Collect(minimap::Scene& scene);
} // namespace enemy_scan
