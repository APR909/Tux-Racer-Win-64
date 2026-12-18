# Optional Bunny Hill visual profile. The original course, maps and physics
# are loaded first. Missing terrain images leave the original bindings intact.
if {[file isfile remaster/snow.rgb]} {
    tux_snow_tex remaster/snow.rgb
}
if {[file isfile remaster/ice.rgb]} {
    tux_ice_tex remaster/ice.rgb
}

# Replace only the evergreen's appearance; tree placement and collision remain
# the same. Other tree and shrub types keep their original textures.
if {[tux_get_param realistic_models] && [file isfile remaster/tree_fir.rgb]} {
    tux_load_texture bunny_fir remaster/tree_fir.rgb 0
    tux_bind_texture tree1 bunny_fir
}

# This mountain panorama is a daytime sky. Keep the original cloudy/night sky
# and lighting rather than displaying a bright daytime scene at night.
if {[tux_get_race_conditions] eq "sunny"} {
    tux_course_light 0 -ambient {0.53 0.58 0.66 1.0} -diffuse {1.0 0.95 0.87 1.0}
    # Start the atmospheric haze beyond the near part of the track. Respect
    # the user's clip distance, even when it is less than 25 metres.
    set bunny_clip [tux_get_param forward_clip_distance]
    # The game creates a bare Tcl interpreter without Tcl_Init; mathfunc
    # min/max are supplied by Tcl's startup scripts and may not exist there.
    set bunny_fog_start [expr {$bunny_clip * 0.33}]
    if {$bunny_fog_start < 0.0} { set bunny_fog_start 0.0 }
    if {$bunny_fog_start > 25.0} { set bunny_fog_start 25.0 }
    tux_fog -on -mode linear -start $bunny_fog_start -end $bunny_clip -colour {0.86 0.91 0.96 1.0}
    unset bunny_clip bunny_fog_start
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
