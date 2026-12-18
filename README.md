# Cubewright

## **萌新的OpenGL试炼**

> This is a 3D game engine that I use for practicing, currently under development. Author: FemboyYora(男娘沫兮花落喵), Project address(GitHub): https://github.com/FemboyYora/Cubewright

## How to Play

* After Downloading make sure the file directory has the following Structure at least:  
    > ├── bin/  
    > │    └── Cubewright.exe  
    > │    └── (DLL Libraries Files)  
    > │  
    > ├── resources/  
    >     └── (Animations, Fonts, Shaders, Scences, Textures... etc)  
 
* Then just run it `Cubewright.exe` is OK.  

## Key Description

* [**WASD**] - Move
* [**Space/Shift**] - Go Up/Down
* [**Alt (Holding)**] - Call the Cursor
* [**F11**] - Toggle Fullscreen Mode
* [**Mouse Wheel**] - FOV Zoom
* [**ESC**] - Open/Close the Menu
* [**F3**] - Open/Close the Debuginfo
* [**E**] - Open/Close the Edit panel
* [**C**] - Open/Close the Preset library panel

## Changelog
* [**1.1.1 (2026.12.19)**]
     - Implemented the preset library from scratch: preset cards with search and category filtering, plus a parameter editor for placing presets into the scene.
     - Built out the edit panel with scene management, model list, and prefab list tabs.
     - Added scene state saving and loading: model and prefab placements persist across restarts via editor_state.json stored in each scene's `data/` directory.
     - Added a Reset Scene action that restores the scene to its initial state.
     - Added click-to-select in the edit viewport: clicking a model or prefab jumps directly to its detail page.
     
* [**1.1.0 (2026.12.18)**]
     - Rename the project name 'CubeDemo' to 'Cubewright'.
     - Added Language switching (Chinese and English only), Key rebinding, Theme style switching, and HUD size/resolution adjustment.
     - Added a preset library, edit mode, and main menu panel with some functionality implemented, and applied responsive design to all these UIs.
     - Added asynchronous, multithreaded parallel resource loading.
     - Added a scene management system.
     - Added an LOD system (the mesh algorithm uses QEM edge collapse).
     
* [**1.0.0 (2025.03.17)**] 
     - Spent a whole early morning finishing v1.0. Hotfixed a batch of missing dependency library issues.
