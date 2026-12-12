<h1>model2Video</h1>
<p>Converts a .glb model (with or without textures) into a transparent and opaque gif using sfml, opengl, and ffmpeg (Only tested on linux as i dont have windows, so it may or may not work)</p>
<h2>How to build:</h2>
<p>requirements: SFML, Assimp, OpenGL, GLM, and ffmpeg <br><br>
  Navigate to model2Video/<br>
  run:<br>
    -cmake -B build<br>
    -cmake --build build</p>
  run model2Video in build/
<h2>How to use</h2>
<p>
  Copy .glb file into assets/in/ <br>
  Run model2Video <br><br>
  Enter the following:<br><br>
   model name (eg: cr.gbl)
   rotation speed (can be negative) <br>
   rotation axis (the axis where the object rotates around <br>
   FOV (Leave blank for best results)<br>
   view offset (how far the camera is position from the origin)<br>
   displacement (how far you travel every frame)<br>
   base model colour (colour if there is no texture)<br>
   light direction (where the light comes from)<br>
   background colour (...background colour)<br>
   opaque bg (1 for opaque, 0 for transparent) <br>
   window width<br>
   window height<br>
   minimum displacement (how close you can get before looping)<br>
   maximum dispalacement (how far you can get before looping) <br>
  output gif (1 for output gif, 0 for not)<br>
  
  
  
</p>
<br><br><br><br>
<img width="800" height="800" alt="cr glb" src="https://github.com/user-attachments/assets/e06cb5e4-8fba-4170-a940-92e7df477f72" />
