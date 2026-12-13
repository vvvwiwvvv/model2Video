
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
  Ensure that assets/ is next to the executable in a terminal<br>
  Copy .glb file into assets/in/ <br>
  Run the executable <br><br>
  Enter the following:
  
| Parameter | Description |
| :--- | :--- |
| model name  |(eg: okuu.gbl)|
| rotation speed| (can be negative) |
| rotation axis |(the axis where the object rotates around |
| FOV |(Leave blank for best results)|
| view offset |(how far the camera is positioned from the origin)|
| displacement| (how far you travel every frame)|
| base model colour |(colour if there is no texture)|
| light direction |(where the light comes from)|
| background colour| (...background colour)|
| opaque bg |(1 for opaque, 0 for transparent) |
| window width|width|
| window height|height|
| minimum displacement |(how close you can get before looping)|
| maximum dispalacement| (how far you can get before looping) |
| output gif |(1 for output gif, 0 for not)|
  

  
  
  
</p>
<br><br><br><br>
<img width="800" height="800" alt="cr glb" src="https://github.com/user-attachments/assets/e06cb5e4-8fba-4170-a940-92e7df477f72" />

