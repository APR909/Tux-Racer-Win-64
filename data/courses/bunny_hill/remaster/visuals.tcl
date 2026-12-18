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
    set bunny_sky_prefix sky_hd_
    # Two additional landscapes shared by related maps; Bunny Hill now uses
    # the forest panorama. The previous panorama remains the safe fallback.
    if {[info exists ::tux_remaster_course]} {
        switch -- $::tux_remaster_course {
            bunny_hill - twisty_slope - bumpy_ride - contrib/ingos_speedway - contrib/jools_big_mountain - contrib/twin_paths {
                set bunny_sky_prefix sky_forest_
            }
            frozen_river - path_of_daggers - contrib/downhill_fear - contrib/ice_canyon - contrib/nebula - contrib/penguins_cant_fly - contrib/sentinel_towers {
                set bunny_sky_prefix sky_glacier_
            }
        }
    }
    set bunny_hd_available 1
    foreach face $bunny_faces {
        if {![file isfile "remaster/${bunny_sky_prefix}${face}.rgb"]} {set bunny_hd_available 0}
    }
    if {!$bunny_hd_available} {
        set bunny_sky_prefix sky_hd_
        set bunny_hd_available 1
        foreach face $bunny_faces {
            if {![file isfile "remaster/${bunny_sky_prefix}${face}.rgb"]} {set bunny_hd_available 0}
        }
        if {!$bunny_hd_available} {set bunny_sky_prefix sky_}
    }
    set bunny_sky_available 1
    foreach face $bunny_faces {
        if {![file isfile "remaster/${bunny_sky_prefix}${face}.rgb"]} {
            set bunny_sky_available 0
        }
    }
    # Load all six faces before replacing any original bindings.
    if {$bunny_sky_available} {
        foreach face $bunny_faces {
            tux_load_texture "bunny_sky_$face" "remaster/${bunny_sky_prefix}${face}.rgb" 0
        }
        foreach face $bunny_faces {
            tux_bind_texture "sky_$face" "bunny_sky_$face"
        }
    }
    unset bunny_faces bunny_sky_available bunny_sky_prefix bunny_hd_available
} elseif {[tux_get_race_conditions] eq "cloudy" || [tux_get_race_conditions] eq "night"} {
    # Keep the original cloudy/night skies while softening lighting and haze.
    if {[tux_get_race_conditions] eq "night"} {
        tux_course_light 0 -ambient {0.25 0.29 0.38 1.0} -diffuse {0.44 0.50 0.63 1.0}
        set bunny_fog_colour {0.24 0.29 0.40 1.0}
    } else {
        tux_course_light 0 -ambient {0.40 0.43 0.48 1.0} -diffuse {0.63 0.65 0.69 1.0}
        set bunny_fog_colour {0.60 0.64 0.70 1.0}
    }
    set bunny_clip [tux_get_param forward_clip_distance]
    set bunny_fog_start [expr {$bunny_clip * 0.25}]
    if {$bunny_fog_start < 0.0} {set bunny_fog_start 0.0}
    if {$bunny_fog_start > 20.0} {set bunny_fog_start 20.0}
    tux_fog -on -mode linear -start $bunny_fog_start -end $bunny_clip -colour $bunny_fog_colour
    unset bunny_fog_colour bunny_clip bunny_fog_start
} elseif {[tux_get_race_conditions] eq "rain" || [tux_get_race_conditions] eq "storm"} {
    # Preserve terrain and physics; change only the shared sky, lighting and fog.
    set bunny_weather [tux_get_race_conditions]
    if {$bunny_weather eq "storm"} {
        tux_course_light 0 -ambient {0.28 0.32 0.39 1.0} -diffuse {0.48 0.53 0.62 1.0}
        set bunny_fog_colour {0.40 0.46 0.53 1.0}
    } else {
        tux_course_light 0 -ambient {0.38 0.43 0.49 1.0} -diffuse {0.68 0.72 0.78 1.0}
        set bunny_fog_colour {0.56 0.62 0.67 1.0}
    }
    set bunny_clip [tux_get_param forward_clip_distance]
    set bunny_fog_start [expr {$bunny_clip * 0.22}]
    if {$bunny_fog_start < 0.0} {set bunny_fog_start 0.0}
    if {$bunny_fog_start > 18.0} {set bunny_fog_start 18.0}
    tux_fog -on -mode linear -start $bunny_fog_start -end $bunny_clip -colour $bunny_fog_colour
    set bunny_faces {front back left right top bottom}
    set bunny_sky_available 1
    foreach face $bunny_faces {
        if {![file isfile "remaster/sky_storm_${face}.rgb"]} {set bunny_sky_available 0}
    }
    if {$bunny_sky_available} {
        foreach face $bunny_faces {
            tux_load_texture "bunny_weather_$face" "remaster/sky_storm_${face}.rgb" 0
        }
        foreach face $bunny_faces {tux_bind_texture "sky_$face" "bunny_weather_$face"}
    }
    unset bunny_weather bunny_fog_colour bunny_clip bunny_fog_start bunny_faces bunny_sky_available
}
