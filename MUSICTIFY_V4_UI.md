# Musictify v4.0.0 — Music-App UI Specification

The goal is an original Musictify interface that combines familiar usability patterns from Spotify, Apple Music, and YouTube Music without copying their logos, artwork, exact layouts, or proprietary assets.

## Visual direction

- Dark-first interface with layered charcoal surfaces, high-contrast white text, muted secondary text, and a Musictify cyan/blue-to-green accent.
- Large artwork-led hero area; artwork is a square tile with rounded visual treatment where supported.
- Clear typography hierarchy: page title, section title, track title, artist/metadata, helper/status text.
- Consistent 8-point spacing rhythm; touch targets sized for phone use.
- No tiny crowded button rows. Actions that do not fit move into an overflow menu or secondary screen.
- Responsive layout: phone-first single column; wider screens may use a two-column library/player layout.

## Main navigation

Use a persistent bottom navigation bar on phone layouts:
1. **Home** — recently played, quick picks, featured local playlists.
2. **Explore** — search and browse the user's local library; online discovery only when a real, permitted service is configured.
3. **Library** — playlists, tracks, albums/folders, imports, and sorting.
4. **Player** — full-screen now-playing experience.

A compact top-level search action should be available from Home, Explore, and Library. AI is a separate tool entry, not a fake music catalogue.

## Home screen

- Greeting and Musictify identity.
- Recently played grid/list based only on real local playback history.
- Quick access tiles for imported music and user playlists.
- Clear empty state with an Import Music action when the library is empty.
- Featured sections must never display fabricated tracks or pretend to be streaming recommendations.

## Explore and search

- Search imported tracks and playlists immediately.
- Filter by track, artist, album, and playlist when metadata exists.
- Empty state distinguishes “nothing imported” from “no search results”.
- Online search/download is not presented as a streaming service unless a lawful, configured provider API actually supports it. No scraping or bypassing access controls.

## Library

- Playlist list with cover collage/placeholders, name, and track count.
- Create, rename, reorder, and delete user playlists.
- Track rows show title and artist when metadata exists; otherwise show filename.
- Import local audio using Android-compatible file selection and persist usable file references safely.
- Sort by title, recently added, and artist when metadata is available.

## Now Playing

- Large album-art area (real artwork when available; consistent generated placeholder otherwise).
- Track title, artist, and source information.
- Previous, play/pause, next, seek/progress, and elapsed/remaining time only when duration is known.
- Queue access and repeat/shuffle controls only when implemented and tested.
- Playback state must match the actual FMOD channel. UI must not claim playing after a failed audio load.
- Mini-player remains visible while navigating Home/Explore/Library and opens the full player when tapped.

## Geometry Dash integration

- Keep the floating music button draggable, position-persistent, edge-clamped, and visible in the editor/game layers where safe.
- Tapping the floating button opens the mini-player or resumes the current session; it must not steal unrelated game/editor touches.
- Avoid placing controls over critical Geometry Dash buttons. Provide a setting to hide the overlay.
- Keep Geometry Dash's own audio state recoverable when Musictify playback stops or fails.

## Technical acceptance checklist

- Android small-screen layout: no clipped text, overlapping controls, or inaccessible actions.
- Every button has a real action and visible feedback.
- Search filters the actual library.
- Import survives app/game restart and handles missing files gracefully.
- Previous/next/play/pause states remain synchronized with audio.
- Empty, loading, permission-denied, unsupported-format, and failure states are designed.
- No fabricated streaming catalogue or claims of unlimited online playback.
- Build both Android architectures where supported, then test in Geometry Dash on a real device.

## Scope boundary

This document specifies the intended v4 interface. It is not evidence that these screens or features have already been implemented. Each screen is complete only after its code is committed, Android builds pass, and the relevant in-game behavior is tested.
