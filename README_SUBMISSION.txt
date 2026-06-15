InventorySFMLSubmission
=======================

This version keeps the original inventory/order processing logic and replaces the console/Qt layer with an SFML desktop GUI.

Highlights
- SFML 3 interface
- dark/light mode switch
- products and orders tabs
- add/search/remove/sort product actions
- concurrent order processing popup
- failed orders are shown in red with the failure reason
- CSV export includes failure reasons

Build in CLion
1. Open this folder as a CLion project.
2. Make sure the project toolchain is your WinLibs/SFML 3 setup.
3. The CMake file currently points to:
   C:/Users/Student/Documents/SFML-3.1.0
   Change that only if your SFML lives somewhere else.
4. Build and run the target InventorySFMLSubmission.
5. If Windows asks for missing DLLs, copy these debug DLLs from your SFML bin folder into cmake-build-debug:
   - sfml-graphics-d-3.dll
   - sfml-window-d-3.dll
   - sfml-system-d-3.dll

Notes
- The GUI preserves the underlying business logic from the original project.
- A small extension was added to store/display a failure reason for failed orders without changing the original success/failure decision logic.
