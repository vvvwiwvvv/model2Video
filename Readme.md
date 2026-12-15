
<h1>model2Video</h1>
<p>Converts a .glb model (with or without textures) into a transparent and opaque gif using sfml, opengl, and ffmpeg (Only tested on linux)</p>
<h2>How to build:</h2>
<p>requirements: SFML, Assimp, OpenGL, GLM, and ffmpeg <br>
  Arch: sudo pacman -S --needed base-devel cmake sfml assimp glm libglvnd ffmpeg<br>
  Ubuntu: sudo apt install -y build-essential cmake pkg-config libsfml-dev libassimp-dev libglm-dev libgl-dev ffmpeg <br><br>

  Navigate to model2Video/<br>
  run:<br>
    -cmake -B build<br>
    -cmake --build build</p>
  run model2Video in build/
<h2>How to use</h2>
<p>
  Ensure that assets/ is next to the executable<br>
  Copy .glb file into assets/in/ <br>
  Run the executable <br><br>

  Select model <br>
  Click to focus text box <br>
  Press run or change the following:
  
| Parameter | Description |
| :--- | :--- |
| Rotation Speed| (Speed multiplier, Can be negative) |
| Rotation Axis |(The axis where the model rotates around, from 0-1, x y z) |
| FOV |(Field of view, leave default for best results)|
| View Offset |(How many units the camera is positioned away from the origin, x y z)|
| Offset per Frame| (How many units the camera travels every frame, x y z)|
| Maximum Displacement |(How close you can get before looping)|
| Minimum Displacement| (How far you can get before looping) |
| Enable Model Texture |(Disables the models texture)|
| Base Model Colour |(Colour of the model if there is no texture, from 0-1, r g b)|
| Light Offset |(The direction where light comes from, 0-1, x y z)|
| Lighten Amount |(How much to brighten the Gif)|
| Contrast Amount |(How much to contrast the Gif)|
| Opaque BG |(Whether the background is opaque in the Gif) |
| Background Colour| (Background colour in the renderer and Gif if opaque)|
| Window Width|(Width of window and Gif)|
| Window Height|(Height of window and Gif)|
| Output Gif |(Whether to output a Gif)|
  

  
  
  
</p>
<br><br><br><br>
<img width="800" height="800" alt="cr glb" src="https://github.com/user-attachments/assets/e06cb5e4-8fba-4170-a940-92e7df477f72" />

