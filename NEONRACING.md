# NeonRacing — independent noncommercial LibreCorsa fork
This repository is a fork maintained by HRPTechAdvisor for personal, noncommercial testing. The original LibreCorsa copyright and credits remain intact. Source code: AGPL-3.0-or-later (see LICENSE). Models, audio and tracks have separate terms (see CREDITS.md and THIRD_PARTY_NOTICES.md). Do not redistribute additional hosted assets or monetize the bundled noncommercial assets.

## Play
The original game is available at https://librecorsa.org/play. This fork is a separate development project. Its own preview must pass the build before use. No app-store publication, hosting purchase, or online service deployment has been authorized. The fork's static preview is limited to its repository content: LC26 and LC25 cars and the original HRP Neon International Speedway. Online modes require a separate backend and are not promised in this preview. Device testing is outstanding.

## Build
Use Node 24 and npm ci, then npm run dev. For a static export use the environment settings in .github/workflows/neonracing-preview.yml. GitHub Actions uploads a preview artifact, not a public website. Fork Actions may require the owner to enable workflows in the Actions tab. Before public hosting, confirm asset rights, test base-path caching and routes, inspect outbound requests, and link corresponding source prominently. No upstream Cloudflare deploy should run on this fork.

## Edition identity
Sean J. Smith / HRPTechAdvisor / DJTP / The Real Established Portal. This edition's visual identity and maintenance are separate from the upstream game's authorship. Original credits and license notices remain applicable. HRP Speedway is independently generated; retired RISE layouts are excluded from the public export by the preview workflow. Runtime verification remains required.
