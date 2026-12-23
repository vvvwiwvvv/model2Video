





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
  Note that for file types that dont have embedded textures, run the renderer and check the terminal output as to what the image file should be named in assets/in/ (eg assets/in/sword_ALB.png) <br>
  If a model has broken textures, try using a type with embedded textures, or use a base colour<br><br>
  
  The sky shaders can be imported from shadertoy (or in a similar format), as long as there aren't any channels used except for noise on channel 0-3<br><br>
  
  The program attempts to find a similar frame to the starting frame for the loop, and scales the speed accordingly<br>
  If the shader is asynchronous, it will choose the closest frame.<br>
  Alternatively enable sky loop bounce, which will bounce the shader back to the starting position<br>
  Sky speed works best with whole integer inputs to avoid cutting, and works with bounce with any value to multiply the ending time <br>
  The camera rotation only works with the sky shader if the shader supports iMouse camera rotation<br><br>
  
  Ensure that assets/ is next to the executable<br>
  Copy the model file into assets/in/ <br>
  Copy the sky shader into assets/shader/ <br>
  Run the executable <br>
  Select model <br>
  Select sky shader (or none) <br>
  Click to focus text box <br>
  Press run or change the following:
  
| Option | Default | Description |
| :--- | :--- | :--- |
| Loop Time | `5.0` | Length of one loop in seconds, for camera, rotation, animation, and sky shaders  |
| Camera Rotation Speed | `1.0` | Speed the camera orbits the model (can be negative) |
| Camera Rotation Offset | `0.0, 0.0, 0.0` | Axis the camera orbits around (from 0–1, x y z) |
| Model Rotation Speed | `1.0` | Speed the model spins (can be negative) |
| Model Rotation Axis Offset | `1.0, 0.0, 0.0` | Axis for model rotation offset (from 0–1, x y z) (do not set as 0.0 0.0 0.0) |
| Model Initial Rotation Angle Offset | `0.0` | Initial angle offset using rotation offset axis |
| Rotation Axis | `0.5, 0.7, 0.3` | The axis the model rotates around (from 0–1, x y z) |
| FOV | `45.0` | Field of view (leave default for best results) |
| View Displacement | `0.0, 0.0, 3.0` | How many units the camera is positioned away from the origin (x y z) |
| Displacement per Frame | `0.0, 0.0, 0.0` | How many units the camera travels per second (x y z) |
| Max Displacement | `30.0` | How far the camera can travel before looping |
| Minimum Displacement | `0.6` | How close the camera can get to the origin before looping |
| Enable Model Texture | `true` | Enables or disables the model's texture |
| Enable Model Animations | `false` | Enables or disables model animation |
| Model Animation Speed | `1.0` | Playback speed multiplier for the animation (can be negative) |
| Model Animation Bounce | `false` | Whether to Bounce the animation instead of looping |
| Model Bounce Linear | `false` | Whether the animation bounce is linear or smoothed |
| Enable Point Cloud | `false` | Render the model as points instead of triangles |
| Point Size | `2.0` | Point size in pixels |
| Fallback Model Colour | `0.2, 0.2, 0.9` | Colour of the model if there is no texture or textures are disabled (from 0–1, r g b) |
| Opaque Background in Gif | `false` | Whether the background is opaque in the Gif |
| Background Colour | `0.0, 0.0, 0.0` | Background colour in the renderer (and Gif if opaque) (from 0–1, r g b) |
| Sky Shader Bounce | `false` | Whether to bounce loop the sky shader |
| Sky Shader Linear Bounce | `false` | Whether the sky bounce is linear or smoothed |
| Sky Shader Speed | `1.0` | Sky shader speed multiplier best results with integer number or decimal |
| Light Offset | `0.5, 1.0, 0.8` | The direction where light comes from (from 0–1, x y z) |
| Light Colour | `0.0, 0.0, 0.0` | Colour of the light (from 0–1, r g b) |
| Use Sky Shader Light | `true` | Whether to use colours from the sky shader for light |
| Use Shadows | `true` | Whether to render shadows based on light direction |
| Lighten Amount | `0.0` | How much to brighten the Gif  |
| Contrast Amount | `1.0` | How much to contrast the Gif |
| Window Width | `800` | Width of the window and Gif |
| Window Height | `800` | Height of the window and Gif |
| Ambient Occlusion Strength | `1.0` | Intensity of the ambient occlusion effect |
| Ambient Occlusion Radius | `0.08` | Radius of ambient occlusion |
| Glow Strength | `1.0` | Intensity of the bloom/glow effect |
| Glow Threshold | `0.0` | Brightness above which pixels glow (from 0–1) |
| Output Gif | `true` | Whether to output a Gif |

  
  
</p>
<br><br><br><br>
<table align="center">
  <tr>
    <td align="center"><a href="https://github.com/user-attachments/assets/e06cb5e4-8fba-4170-a940-92e7df477f72"><img src="https://github.com/user-attachments/assets/e06cb5e4-8fba-4170-a940-92e7df477f72" width="200" height="200" alt="cr"></a></td>
    <td align="center"><a href="https://github.com/user-attachments/assets/c2188d7f-3487-4921-b2d6-67aac985e84d"><img src="https://github.com/user-attachments/assets/c2188d7f-3487-4921-b2d6-67aac985e84d" width="200" height="200" alt="okuu"></a></td>
    <td align="center"><a href="https://github.com/user-attachments/assets/6519d400-1e3b-4513-8ecc-455284d6001e"><img src="https://github.com/user-attachments/assets/6519d400-1e3b-4513-8ecc-455284d6001e" width="200" height="200" alt="lance"></a></td>
  </tr>
  <tr>
    <td align="center"><a href="https://github.com/user-attachments/assets/6bb0f708-3933-4cf0-88ba-3ed532226e9d"><img src="https://github.com/user-attachments/assets/6bb0f708-3933-4cf0-88ba-3ed532226e9d" width="200" height="200" alt="rigged"></a></td>
    <td align="center"><a href="https://github.com/user-attachments/assets/d6fefc27-85d4-4184-902e-6c48b75e5b5f"><img src="https://github.com/user-attachments/assets/d6fefc27-85d4-4184-902e-6c48b75e5b5f" width="200" height="200" alt="ion"></a></td>
    <td align="center"><a href="https://github.com/user-attachments/assets/b1dfdd2d-1fc1-42a8-b2c5-5db978832694"><img src="https://github.com/user-attachments/assets/b1dfdd2d-1fc1-42a8-b2c5-5db978832694" width="200" height="200" alt="galaxy_collide_2"></a></td>
  </tr>
  <tr>
    <td align="center"><a href="https://github.com/user-attachments/assets/85a6c7db-f740-4ec3-9929-c197444ffd76"><img src="https://github.com/user-attachments/assets/85a6c7db-f740-4ec3-9929-c197444ffd76" width="200" height="200" alt="meter"></a></td>
    <td align="center"><a href="https://github.com/user-attachments/assets/60ebaffa-0eda-42d0-99ae-e38ed5e21ff6"><img src="https://github.com/user-attachments/assets/60ebaffa-0eda-42d0-99ae-e38ed5e21ff6" width="200" height="200" alt="clock"></a></td>
    <td align="center"><a href="https://github.com/user-attachments/assets/c14d2cea-826b-4cf5-817b-93eee8348058"><img src="https://github.com/user-attachments/assets/c14d2cea-826b-4cf5-817b-93eee8348058" width="200" height="200" alt="elaina"></a></td>
  </tr>
</table>

