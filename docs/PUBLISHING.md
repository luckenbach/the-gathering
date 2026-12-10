# Publish this project on GitHub

You only need a browser and your GitHub account. No Git commands are required.

1. Extract `TheGathering-0.1.0.zip` somewhere convenient.
2. Sign in to GitHub and open https://github.com/new.
3. Repository name: `the-gathering`.
4. Description: `The Gathering — Open Life Counter Multiplayer for ESP32, with Didget mixed-mode and unofficial Soul Dial compatibility.`
5. Choose **Public**. Leave GitHub's generated README, license and .gitignore
   options off: this package already contains those files. Create the repository.
6. Use the empty repository's **uploading an existing file** link, or
   **Add file → Upload files**. Open the extracted `TheGathering`
   folder and drag its **contents** into the upload area. Preserve the folders
   (`src`, `docs`, `examples`, `tests`, `.github`). The README, LICENSE and
   library.properties should end up at the repository root, not one folder down.
7. Include the dot-prefixed `.github` and `.gitignore` items. If your file browser
   hides them, enable hidden items. Add an initial commit message such as
   `Initial mixed multiplayer SDK community draft` and finish the upload/commit.
8. Check that README renders and that the **Actions** tab runs the two checks.
   Review any failed check before describing a build as passing on GitHub.
9. Optionally create a release tagged `v0.1.0`, title `0.1.0 — Community draft`,
   and attach the ZIP for Arduino users. State that extracted-example hardware
   verification is pending; link docs/VALIDATION.md.
10. Share the repository URL. Builders can download the source, read the
    integration instructions, and give the URL to their coding assistant.

**Only upload this extracted package. Never upload the parent Didget workspace.**
Do not upload full firmware releases, captures, private folders, credentials or
signing files alongside it. A .gitignore helps future edits but cannot prevent
someone manually uploading files through the web UI.

GitHub's official instructions:

- https://docs.github.com/en/repositories/creating-and-managing-repositories/creating-a-new-repository
- https://docs.github.com/en/repositories/working-with-files/managing-files/adding-a-file-to-a-repository

If maintaining the project later becomes easier with GitHub Desktop or Git,
clone this standalone repository. Do not turn the whole private Didget project
into a public repository. Keep release versions and compatibility reports current.
