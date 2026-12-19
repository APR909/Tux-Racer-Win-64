# Ensure snow sliding uses its new loop, while flight retains the airy original.
set root [file normalize [file join [file dirname [info script]] ..]]
set f [open [file join $root data tuxracer_init.tcl] r]
set text [read $f]; close $f
set start [string first "# Snow sliding:" $text]
set end [string first "# Rock Sliding" $text]
if {$start < 0 || $end <= $start} {error "Snow sound setup section missing"}
set sound_setup [string range $text $start [expr {$end - 1}]]

proc tux_load_sound {name path} {
    lappend ::loads [list $name $path]
    expr {[lsearch -exact $::failed_paths $path] < 0}
}
proc tux_bind_sounds {context args} {
    lappend ::bindings [linsert $args 0 $context]
}

foreach failed_paths {{} {sounds/tux_snow_slide.wav} {sounds/tux_snow_slide.wav sounds/tux_on_snow1.wav}} {
    set ::failed_paths $failed_paths
    set ::loads {}
    set ::bindings {}
    eval $sound_setup

    set snow_load [lsearch -exact $loads {snow_sound sounds/tux_snow_slide.wav}]
    set snow_fallback [lsearch -exact $loads {snow_sound sounds/tux_on_snow1.wav}]
    set flying_load [lsearch -exact $loads {flying_sound sounds/tux_on_snow1.wav}]
    set snow_binding [lsearch -exact $bindings {snow_sound snow_sound}]
    set flying_binding [lsearch -exact $bindings {flying_sound flying_sound}]

    if {$snow_load < 0 || $flying_load < 0} {
        error "Snow or flying sound was not attempted: $loads / $bindings"
    }
    if {[lsearch -exact $failed_paths sounds/tux_on_snow1.wav] < 0 && $flying_binding < 0} {
        error "Available flight sound was not bound: $loads / $bindings"
    }
    if {[lsearch -exact $failed_paths sounds/tux_on_snow1.wav] >= 0 && $flying_binding >= 0} {
        error "Missing flight sound must remain unbound: $loads / $bindings"
    }
    if {[lsearch -exact $failed_paths sounds/tux_snow_slide.wav] < 0} {
        if {$snow_fallback >= 0 || $snow_binding < 0} {
            error "Preferred snow loop was not bound exclusively: $loads / $bindings"
        }
    } elseif {[lsearch -exact $failed_paths sounds/tux_on_snow1.wav] < 0} {
        if {$snow_fallback <= $snow_load || $snow_binding < 0} {
            error "Original snow sound did not act as fallback: $loads / $bindings"
        }
    } elseif {$snow_binding >= 0 || $snow_fallback <= $snow_load} {
        error "Missing snow files should leave snow unbound: $loads / $bindings"
    }
}
puts "Dedicated snow-slide loop, original fallback and flying sound binding passed"
