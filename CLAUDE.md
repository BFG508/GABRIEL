# Instructions for Claude Code

## Shared guide

Before exploring, editing, or running programs, read [AI.md](AI.md) in full.
Apply that guide throughout the entire task; it collects GABRIEL's common rules.

## Context loading

Claude Code imports the guide via this directive, relative to this file:

@./AI.md

If the import is unavailable or the full contents were not loaded, read
`AI.md` explicitly from the repository root.

Use `/context` to check which instruction files were loaded and `/memory`
to open or edit them. After updating the guide, verify that the context
contains the latest version or re-read it explicitly.

Reference: [Claude Code memory and imports](https://code.claude.com/docs/en/memory).
