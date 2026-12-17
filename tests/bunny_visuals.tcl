# Exercise the profile in each weather condition using the real asset paths.
set root [file normalize [file join [file dirname [info script]] ..]]
cd [file join $root data courses bunny_hill]
proc tux_snow_tex {path} { lappend ::textures snow $path }
proc tux_ice_tex {path} { lappend ::textures ice $path }
proc tux_get_race_conditions {} { return $::weather }
proc tux_get_param {name} { if {$name ne "realistic_models"} {error "Unexpected parameter"}; return $::models }
proc tux_course_light {args} { lappend ::lights $args }
proc tux_fog {args} { lappend ::fogs $args }
proc tux_load_texture {name path repeat} { lappend ::skyloads [list $name $path $repeat] }
proc tux_bind_texture {binding name} { lappend ::skybinds [list $binding $name] }
set models 1
foreach weather {sunny cloudy night} {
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
        foreach face {front back left right top bottom} {
            if {[lsearch -exact $skyloads [list bunny_sky_$face remaster/sky_${face}.rgb 0]] < 0 ||
                [lsearch -exact $skybinds [list sky_$face bunny_sky_$face]] < 0} {
                error "Missing sky face $face"
            }
        }
        if {[llength $skyloads] != 7 || [llength $skybinds] != 7} {error "Wrong texture count"}
    } elseif {[llength $lights] != 0 || [llength $fogs] != 0 || [llength $skyloads] != 1 || [llength $skybinds] != 1} {
        error "Unexpected $weather sky or lighting override"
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
