# Exercise the profile in each weather condition using the real asset paths.
set root [file normalize [file join [file dirname [info script]] ..]]
cd [file join $root data courses bunny_hill]
proc tux_snow_tex {path} { lappend ::textures snow $path }
proc tux_ice_tex {path} { lappend ::textures ice $path }
proc tux_get_race_conditions {} { return $::weather }
set clip_distance 75
proc tux_get_param {name} {
    if {$name eq "realistic_models"} {return $::models}
    if {$name eq "forward_clip_distance"} {return $::clip_distance}
    error "Unexpected parameter: $name"
}
proc tux_course_light {args} { lappend ::lights $args }
proc tux_fog {args} { lappend ::fogs $args }
proc tux_load_texture {name path repeat} { lappend ::skyloads [list $name $path $repeat] }
proc tux_bind_texture {binding name} { lappend ::skybinds [list $binding $name] }
set models 1
set ::tux_remaster_course bunny_hill
foreach weather {sunny cloudy night rain storm} {
    set textures {}
    set lights {}
    set fogs {}
    set skyloads {}
    set skybinds {}
    source remaster/visuals.tcl
    if {$textures ne {snow remaster/snow.rgb ice remaster/ice.rgb}} {
        error "Missing or incorrect terrain textures: $textures"
    }
    if {$weather eq "sunny"} {
        if {[llength $lights] != 1 || [lindex [lindex $lights 0] 0] != 0 || [llength $fogs] != 1} {
            error "Sunny lighting or fog override missing"
        }
        set fog [lindex $fogs 0]
        if {[lindex $fog 4] < 0 || [lindex $fog 4] >= [lindex $fog 6]} {
            error "Invalid sunny fog range: $fog"
        }
        foreach face {front back left right top bottom} {
            if {[lsearch -exact $skyloads [list bunny_sky_$face remaster/sky_forest_${face}.rgb 0]] < 0 ||
                [lsearch -exact $skybinds [list sky_$face bunny_sky_$face]] < 0} {
                error "Missing sky face $face"
            }
        }
        if {[llength $skyloads] != 7 || [llength $skybinds] != 7} {error "Wrong texture count"}
    } elseif {$weather eq "rain" || $weather eq "storm"} {
        if {[llength $lights] != 1 || [llength $fogs] != 1 || [llength $skyloads] != 7 || [llength $skybinds] != 7} {
            error "Missing $weather weather profile"
        }
        foreach face {front back left right top bottom} {
            if {[lsearch -exact $skyloads [list bunny_weather_$face remaster/sky_storm_${face}.rgb 0]] < 0 ||
                [lsearch -exact $skybinds [list sky_$face bunny_weather_$face]] < 0} {error "Missing storm sky $face"}
        }
    } elseif {[llength $lights] != 1 || [llength $fogs] != 1 || [llength $skyloads] != 1 || [llength $skybinds] != 1} {
        error "Wrong $weather lighting or unexpected sky override"
    }
    if {[lsearch -exact $skyloads [list bunny_fir remaster/tree_fir.rgb 0]] < 0 ||
        [lsearch -exact $skybinds [list tree1 bunny_fir]] < 0} {error "Tree visual missing"}
}
set models 0
set weather night
set textures {}; set lights {}; set fogs {}; set skyloads {}; set skybinds {}
source remaster/visuals.tcl
if {[llength $skyloads] != 0 || [llength $skybinds] != 0} {error "Disabled models still replaced tree"}
puts "Bunny Hill visual profile checks passed"

set models 0; set weather sunny; set clip_distance 10
set textures {}; set lights {}; set fogs {}; set skyloads {}; set skybinds {}
source remaster/visuals.tcl
set fog [lindex $fogs 0]
if {[lindex $fog 4] < 0 || [lindex $fog 4] >= [lindex $fog 6] || [lindex $fog 6] != 10} {
    error "Invalid fog range with short clip distance: $fog"
}

# Simulate missing HD files without modifying the checkout. Sunny reuses the
# original remaster sky; rainy weather retains its previously bound cloudy sky.
rename file weather_real_file
proc file {subcmd args} {
    if {$subcmd eq "isfile" && ([string match "remaster/sky_forest_*" [lindex $args 0]] ||
                                [string match "remaster/sky_hd_*" [lindex $args 0]] ||
                                [string match "remaster/sky_storm_*" [lindex $args 0]])} {return 0}
    return [uplevel 1 [list weather_real_file $subcmd {*}$args]]
}
set models 0; set weather sunny; set clip_distance 75
set textures {}; set lights {}; set fogs {}; set skyloads {}; set skybinds {}
source remaster/visuals.tcl
foreach face {front back left right top bottom} {
    if {[lsearch -exact $skyloads [list bunny_sky_$face remaster/sky_${face}.rgb 0]] < 0} {error "Missing legacy sky fallback"}
}
set weather rain; set skyloads {}; set skybinds {}; set lights {}; set fogs {}
source remaster/visuals.tcl
if {[llength $skyloads] != 0 || [llength $skybinds] != 0 || [llength $lights] != 1 || [llength $fogs] != 1} {
    error "Rain missing HD sky should keep original cloudy binding"
}
puts "HD weather asset fallback checks passed"

# Regional sunny skies are selected by course, with a complete-set fallback.
rename file {}
rename weather_real_file file
set models 0; set weather sunny
foreach {course prefix} {bunny_hill sky_forest_ twisty_slope sky_forest_ frozen_river sky_glacier_ contrib/ice_canyon sky_glacier_} {
    set ::tux_remaster_course $course
    set textures {}; set lights {}; set fogs {}; set skyloads {}; set skybinds {}
    source remaster/visuals.tcl
    foreach face {front back left right top bottom} {
        if {[lsearch -exact $skyloads [list bunny_sky_$face remaster/${prefix}${face}.rgb 0]] < 0} {error "Wrong sky for $course: $face"}
    }
}
rename file weather_real_file
proc file {subcmd args} {
    if {$subcmd eq "isfile" && [string match "remaster/sky_forest_*" [lindex $args 0]]} {return 0}
    return [uplevel 1 [list weather_real_file $subcmd {*}$args]]
}
set ::tux_remaster_course twisty_slope
set textures {}; set lights {}; set fogs {}; set skyloads {}; set skybinds {}
source remaster/visuals.tcl
foreach face {front back left right top bottom} {
    if {[lsearch -exact $skyloads [list bunny_sky_$face remaster/sky_hd_${face}.rgb 0]] < 0} {error "Missing regional fallback $face"}
}
puts "Regional sky selection and fallback checks passed"
