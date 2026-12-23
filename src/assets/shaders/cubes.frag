/*
    I wanna start making a tunnel with a grid of boxes or vexels well see.
    I got inspired by the awakening of ultron, the scene was like a server
    with cubes circuit style. But today I just saw some christmas gifts.
    
    I usually spend a lot of time in the shapes, maybe this time I should 
    spend more time in matrerials and light and see how that goes.
    
    The last shader looked like xmas gifts for me, to my wife it looked like 
    morgue, my ideal inspiration was more circuit, inside a computer kind of 
    thing so I think I should go with a transparent material, I've used an 
    interesting formula from Shane so maybe I'll use that one.
    
    Okay this is looking good. I have 20fps extras to try to add more things.
*/

#define R iResolution.xy

// vec3 to float. 
float hash31(vec3 p){
    return fract(sin(dot(p, vec3(12.989, 78.233, 57.263)))*43758.5453);
}

// iq
float sdBox( vec3 p, vec3 b )
{
  vec3 q = abs(p) - b;
  return length(max(q,0.0)) + min(max(q.x,max(q.y,q.z)),0.0);
}

// @Shane
// Speaking of lazy, here's some global glow variables. :D
// Glow: XYZ is for color (unused), and W is for individual 
// blocks.
vec3 gID;
float gCore;

float gCoreD;
vec3 gCoreID;

vec4 gGlow = vec4(0);


// Create the wall of boxes, I should use some mirrors, the wall seems kind of 
// empty so maybe I'll try something else.
float map(vec3 p)
{
    vec3 p1 = p, p2 = p;
    
    vec2 a = abs(p1.xy);
    
    // put the nearer wall on y, so every wall becomes the same wall
    //if (a.x > a.y) a = a.yx;
    p1.xy = a;
    p1.y -= 8.;
    
    p1.y = abs(p1.y) - 4.;
    
    // cells 
    float celx = 2., celz = 2.;
    
    vec2 id1 = floor(p1.xz/celx) + .5;
    
    // repetition
    p1 = vec3(
            mod(p1.x, celx) - .5*celx,
            p1.y,
            mod(p1.z, celx) - .5*celx
            );
    
    
    // another way to have more boxes in the background might use it later
    p2.x = abs(p2.x) - 5.;
    
    // side boxes repeat in y z,
    vec2 id2 = floor(vec2((p2.y + 4.)/celz, p2.z/celx)) + .5;
    
    // repetition
    p2 = vec3(
            p2.x + 0.,
            mod(p2.y, celz) - .5*celz,
            mod(p2.z, celx) - .5*celx
            );
    
    // height 
    float h1 = hash31(vec3(id1, 1.)) * 0.5 + 0.6,
          h2 = hash31(vec3(id2, 2.)) * 0.5 + 0.4;
    
    
    // lights animation.
    gGlow.w = smoothstep(.992, .997, sin(h1*6.2831 + iTime/4.)*.5 + .5);
    
    //gGlow.w = rnd>.05? 0. : 1.; // Static version.
    
    // boxes
    float d1 = abs(sdBox(p1,vec3(h2,h1,0.5))) - 0.01;
    float d4 = abs(sdBox(p1,vec3(0.7/4.,h1/4.,0.5/4.))) - 0.0;
    
    // remove the boxes overlapping
    if (id1.x < 3. && id1.x > 2.){ d1 = 1e5; d4 = 1e5;}
    
    // left right 
    float d2 = abs(sdBox(p2,vec3(h2, h1,0.5))) -0.01;
    float d3 = abs(sdBox(p2,vec3(h2/3., 0.2,0.15))) -0.0;
    
    // the core counts for its own cell too
    gID = min(d1,d4) < min(d2,d3) ? vec3(id1, 1.) : vec3(id2, 2.);

    // is the core closer than the glass?
    gCore = min(d3,d4) < min(d1,d2) ? 1. : 0.;
    
    // nearest core and its cell, for its light
    gCoreD = min(d3, d4);
    gCoreID = d4 < d3 ? vec3(id1, 1.) : vec3(id2, 2.);

    return min(min(min(d1,d4),d3),d2);
}

const vec3  GLOW_COLOR   = vec3(1.00, 0.185, 0.060); 
const float GLOW_STRENGTH= 0.040;                  
const float GLOW_FALLOFF = 220.0;   

void mainImage( out vec4 O, in vec2 I )
{
    vec2 uv = (2. * I - R.xy) / R.y;
    
    vec3 ro = vec3(0,0,-iTime*3.),
         rd = normalize(vec3(uv, -1)), p, col=vec3(0,0,0.1);
    
    float dt = 0.;
    
    // Zero out the glow.
    vec3 glow = vec3(0);
    
    
    // @Shane transparency
    // Ray distance, bail out layer number, surface distance and normalized accumulated distance.
	float t=0., layers=0., d, aD, sOne, sTwo;
    
    // Unit ray jitter is another way to hide artifacts. It can also trick the viewer into believing
    // something hard core, like global illumination, is happening. :)
    rd *= 0.985 + hash31(rd)*.05;
    
    // Surface distance threshold. Smaller numbers give a sharper object. I deliberately
    // wanted some blur, so bumped it up slightly.
    float thD = .015; // + smoothstep(-0.2, 0.2, sin(iTime*1.75 - 3.14159*0.4))*0.025;
	
    // add a refraction ray direction 
    vec3 refRd = vec3(0);
    
    // save the glow now, before calcNormal calls map again
    //vec3 svGlow = gGlow.xyz;

    for(int i = 0; i<70; i++)
    {
        // Break conditions. Anything that can help you bail early usually increases frame rate.
        if(layers>20. || col.x<0.0 || dt>20.) break;
        
        p = ro + rd*dt;
        
        float h = map(p);
        
        // nearest core's color: same +70. seed as the cores
        vec3 coreCol = hash31(gCoreID + vec3(0, 0, 70.)) > .5
                     ? vec3(1., .12, .04) : vec3(.1, .45, 1.);
                             
        // If we get within a certain distance of the surface, accumulate some surface values.
        // Values further away have less influence on the total.
        //
        // aD - Accumulated distance. I interpolated aD on a whim (see below), because it seemed 
        // to look nicer.
        //
        // 1/.(1. + t*t*.25) - Basic distance attenuation. Feel free to substitute your own.
        // Normalized distance from the surface threshold value to our current isosurface value.
        // this is an abs value function going down from 1 on the y ^ axis at 0 on the x 
        // axis between .02
        aD = (thD-abs(h)*5./15.)/thD;
        
        if(aD>0.) { 
            // one random number per box picks the glass color
            float m = hash31(gID);
            // dim glass, lit by its core, fading with distance
            
            vec3 albedo = vec3(1);//vec3(0.9,0,.2);
            //if (m > .5)  albedo = vec3(.1, .8, .9);
            //if (m > .7) albedo = vec3(.4, .15, .9);
            
            // two more random numbers per box; new seeds so glow doesn't follow color
            float s = hash31(gID + vec3(0, 0, 50.)),
                  r = hash31(gID + vec3(0, 0, 20.));
            
            // some boxes will glow now
            float w = .1 + .3*sin(iTime*6. + r*6.2831),
                  g = step(.5, s)*smoothstep(.1, .5, w);
            
            // cores glow red or blue; own seed per box
            if (gCore > .5) {
                float c = hash31(gID + vec3(0, 0, 70.));
                albedo = c > .5 ? vec3(1., .12, .04)*2.5 * (.5 + 5.*g)
                                : vec3(.1, .45, 1.)*2.5 *(.5 + 5.*g);
            } 
            // Smoothly interpolate the accumulated surface distance value, then apply some
            // basic falloff (fog, if you prefer) using the camera to surface distance, "t."
            // glow only brightens this layer, so add it and never multiply col
            col += albedo*aD*aD*(5. - 2.*aD) / (1. + dt*dt*.2)*.31 *(.2 + 1.*g); 
            
            layers++;
        }
        // one step size, used by the glow and the march
        float stp = max(abs(h)*.5, thD*1.2),

        // glowing parameters
              dFrame = gCoreD,   
              fall    = 2.0 / (1.0 + dFrame*dFrame*GLOW_FALLOFF),
              mask    = smoothstep(2., 0.0, abs(dFrame));

        col += coreCol*40.*stp*fall*mask / (1. + dt*dt*.2);

        dt += stp;
        
    }
    

    // fog
    //col = mix(col, vec3(0,0,0.1), 1.0 - exp(-0.0001 * dt * dt * dt));
    col = 1. - exp( -col );
    
    O = vec4(col,1);
}
