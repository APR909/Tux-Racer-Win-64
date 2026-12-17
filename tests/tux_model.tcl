# Compare scene graph and animation joint definitions without requiring OpenGL.
set root [file normalize [file join [file dirname [info script]] .. data]]
proc scene_calls {script} {
    set i [interp create]
    $i eval {
        set calls {}
        proc unknown {cmd args} {
            if {![string match tux_* $cmd]} { error "Unexpected command $cmd" }
            if {$cmd ni {tux_material}} { lappend ::calls [linsert $args 0 $cmd] }
        }
    }
    $i eval [list source $script]
    set result [$i eval {set calls}]
    interp delete $i
    return $result
}
set original [scene_calls [file join $root tux.tcl]]
set variant [scene_calls [file join $root remaster tux.tcl]]
if {$original ne $variant} { error "Remastered Tux changes scene graph, transforms or animation joint commands" }
puts "Tux model hierarchy and joint checks passed"
