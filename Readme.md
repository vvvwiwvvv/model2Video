
<h1>model2Video</h1>
<p>Converts most model file types (with or without textures) into a transparent and opaque gif using sfml, opengl, and ffmpeg (Only tested on linux)</p>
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
  Copy the model file into assets/in/ <br>
  Run the executable <br>
  Note that for file types that dont have embedded textures (most of them minus .glb) and contain a separate image file, run the renderer and check the terminal output as to what the image file should be named in assets/in/ (eg sword_ALB.png) <br>
  If a model has broken textures, try using a type with embedded textures, or use a base colour<br>
  The sky shaders can be imported from shadertoy, aslong as there arent any channels used excpet for noise on channel 0, the loop is hard to synchronise with the model, so the program attempts to find a similar frame to the starting frame, and scales the speed accordingly, if the shader is asynchonous, it will choose the closest frame, alternatively enable sky loop bounce, which will bounce the shader back to the starting position, there is also sky speed, which works with bouce to choose what time to bounce to and from, however disables the best try attempt and simply uses the current frame, which may not look good in the gif, but looks better in the program itslef<br>
  
  Select model <br>
  Select sky shader (or none) <br>
  Click to focus text box <br>
  Press run or change the following:
  
| Option | Default | Description |
| :--- | :--- | :--- |
| Rotation Speed | `2.0` | Speed multiplier (can be negative) |
| Rotation Axis | `0.5, 0.7, 0.3` | The axis the model rotates around (from 0–1, x y z) |
| FOV | `45.0` | Field of view (leave default for best results) |
| View Offset | `0.0, 0.0, 3.0` | How many units the camera is positioned away from the origin (x y z) |
| Offset per Frame | `0.0, 0.0, 0.0` | How many units the camera travels per second (x y z) |
| Maximum Displacement | `30.0` | How far the camera can travel before looping |
| Minimum Displacement | `0.6` | How close the camera can get to the origin before looping |
| Enable Model Texture | `true` | Enables or disables the model's texture |
| Base Model Colour | `0.2, 0.2, 0.9` | Colour of the model if there is no texture or textures are disabled (from 0–1, r g b) |
| Light Offset | `0.5, 1.0, 0.8` | The direction where light comes from (0–1, x y z) |
| Opaque BG | `false` | Whether the background is opaque in the Gif |
| Background Colour | `0.0, 0.0, 0.0` | Background colour in the renderer and Gif if opaque (from 0–1, r g b) |
| Sky Shader Bounce | `false` | Whether to bounce loop sky |
| Sky Shader Speed Mult | `1` | Sky shader Speed multiplier, this overrides the best try loop, but works with bounce |
| Light Colour | `0.0 0.0 0.0 0.0` | Colour of light |
|Use Sky Shader Light | `true` | Use colours from sky for light |
| Lighten Amount | `0.0` | How much to brighten the Gif |
| Contrast Amount | `1.0` | How much to contrast the Gif |
| Window Width | `800` | Width of window and Gif |
| Window Height | `800` | Height of window and Gif |
| Output Gif | `true` | Whether to output a Gif |
  

  
  
  
</p>
<br><br><br><br>
<img width="800" height="800" alt="cr glb" src="https://github.com/user-attachments/assets/e06cb5e4-8fba-4170-a940-92e7df477f72" />

