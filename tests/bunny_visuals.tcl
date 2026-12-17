# Exercise the profile in each weather condition using the real asset paths.
set root [file normalize [file join [file dirname [info script]] ..]]
cd [file join $root data courses bunny_hill]
proc tux_snow_tex {path} { lappend ::textures snow $path }
proc tux_ice_tex {path} { lappend ::textures ice $path }
proc tux_get_race_conditions {} { return $::weather }
proc tux_course_light {args} { lappend ::lights $args }
foreach weather {sunny cloudy night} {
    set textures {}
    set lights {}
    source remaster/visuals.tcl
    if {$textures ne {snow remaster/snow.rgb ice remaster/ice.rgb}} {
        error "Missing or incorrect terrain textures: $textures"
    }
    if {$weather eq "sunny"} {
        if {[llength $lights] != 1 || [lindex [lindex $lights 0] 0] != 0} {
            error "Sunny lighting override missing or invalid: $lights"
        }
    } elseif {[llength $lights] != 0} {
        error "Unexpected $weather lighting override: $lights"
    }
}
puts "Bunny Hill visual profile checks passed"
