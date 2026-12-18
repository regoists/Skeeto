#include "view/skeeto_freecam.h"
#include <cassert>
#include <cstdio>

using namespace skeeto_freecam;
using namespace std::chrono;

int main() {
	const auto start = Camera::Clock::time_point{} + seconds(1);
	const Input forward{1,0,0};
	for (int fps : {60, 144, 240, 360}) {
		Camera camera;
		MouseQueue mouse;
		camera.Start({}, {});
		camera.Frame(forward, mouse, start);
		for (int i=1; i<=fps; ++i) {
			const auto frame = start + nanoseconds(1000000000LL*i/fps);
			const float before = camera.origin.x;
			camera.Frame(forward, mouse, frame);
			assert(camera.origin.x > before);
			camera.Frame(forward, mouse, frame);
		}
		// One second from rest with the default 120 ms acceleration constant.
		assert(std::abs(camera.origin.x - 880.029f) < .01f);
		camera.Halt();
		const float stopped = camera.origin.x;
		camera.Frame(forward, mouse, start + milliseconds(1010));
		camera.Frame(forward, mouse, start + milliseconds(1300));
		assert(camera.origin.x == stopped);
		for (int i=1; i<=fps; ++i) {
			const float yaw = camera.angles.y;
			mouse.Push(1,0);
			camera.Frame({}, mouse, start + milliseconds(1300) + nanoseconds(1000000000LL*i/fps));
			assert(camera.angles.y < yaw && mouse.x == 0);
		}
		assert(std::abs(camera.angles.y + .022f*fps) < .001f);
		std::printf("%d fps: x=%.4f yaw=%.4f\n", fps, camera.origin.x, camera.angles.y);
	}
}
