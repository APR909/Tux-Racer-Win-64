# Optional Bunny Hill visual profile. The original course, maps and physics
# are loaded first. Missing terrain images leave the original bindings intact.
if {[file isfile remaster/snow.rgb]} {
    tux_snow_tex remaster/snow.rgb
}
if {[file isfile remaster/ice.rgb]} {
    tux_ice_tex remaster/ice.rgb
}

# This mountain panorama is a daytime sky. Keep the original cloudy/night sky
# and lighting rather than displaying a bright daytime scene at night.
if {[tux_get_race_conditions] eq "sunny"} {
    tux_course_light 0 -ambient {0.53 0.58 0.66 1.0} -diffuse {1.0 0.95 0.87 1.0}
    tux_fog -colour {0.86 0.91 0.96 1.0}
    set bunny_faces {front back left right top bottom}
    set bunny_sky_available 1
    foreach face $bunny_faces {
        if {![file isfile "remaster/sky_${face}.rgb"]} {
            set bunny_sky_available 0
        }
    }
    # Load all six faces before replacing any original bindings.
    if {$bunny_sky_available} {
        foreach face $bunny_faces {
            tux_load_texture "bunny_sky_$face" "remaster/sky_${face}.rgb" 0
        }
        foreach face $bunny_faces {
            tux_bind_texture "sky_$face" "bunny_sky_$face"
        }
    }
    unset bunny_faces bunny_sky_available
}
