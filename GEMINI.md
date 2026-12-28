# Instructions for Gemini CLI

## Shared guide

Before exploring, editing, or running programs, read [AI.md](AI.md) in full.
Apply that guide throughout the entire task; it collects GABRIEL's common rules.

## Context loading

Gemini CLI imports the guide via this directive, relative to this file:

@./AI.md

If the import is unavailable or the full contents were not loaded, read
`AI.md` explicitly from the repository root.

Use `/memory show` to inspect the loaded context and `/memory reload` to
reload it after modifying this entry file or the shared guide.

Reference: [Gemini CLI context and imports](https://geminicli.com/docs/cli/gemini-md/).
