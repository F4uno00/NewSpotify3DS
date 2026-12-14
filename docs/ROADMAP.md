# NewSpotify3DS
## 0.1.0 Alpha
Native homebrew audio diagnostic. A plays a generated 440 Hz tone; START exits.
The initial build is 3DSX for Homebrew Launcher, not CIA.
## Next
- Validate build and physical audio output.
- Add graphical interface and supported OAuth PKCE flow.
- Add supported Spotify metadata and remote playback controls.
- Investigate authorized on-device playback options. Spotify Web API does not provide full audio streams. No direct streaming is implemented.
- Package CIA after validating the prototype.
Never commit account tokens or client secrets.
