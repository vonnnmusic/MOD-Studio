# Build MOD Studio without installing developer tools on your Mac

This project includes a GitHub Actions workflow at `.github/workflows/build-macos.yml`.
GitHub's hosted macOS machine runs CMake and compiles the app; the tools are installed on that hosted machine, not on your Mac.

## One-time setup

1. Create or sign in to a GitHub account at https://github.com.
2. Create a new **private** repository named `MOD-Studio` (leave it empty; do not add a README or license).
3. On GitHub, choose **Add file → Upload files** and upload the contents of this `MOD_Studio` folder. Make sure the `.github/workflows/build-macos.yml` file is included. If the website hides dot-folders, use GitHub Desktop or the repository's web editor to add that workflow file.
4. Commit the upload to the `main` branch.
5. Open the repository's **Actions** tab. Select **Build MOD Studio for macOS**, then choose **Run workflow** if it did not start automatically.
6. When the run finishes successfully, open it and download the `MOD-Studio-macOS` artifact.
7. Unzip the downloaded artifact. It contains `MOD Studio.app`.

## Important notes

- This workflow requests a universal macOS build for Apple Silicon and Intel Macs.
- The first build downloads JUCE 8.0.6 from its official Git repository, so the hosted runner needs internet access.
- The app is not code-signed or notarized in this starter workflow. macOS may warn when opening it. Do not bypass security warnings unless you trust the build and its source.
- A successful cloud build only packages the current starter application. This is not yet a complete DAW; see `README.md` for the current feature scope and next milestones.
- This workflow currently builds macOS only. A separate Windows workflow can be added for Windows installers.
