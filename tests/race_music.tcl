# Test both music bindings and graceful omission when either original is missing.
set root [file normalize [file join [file dirname [info script]] ..]]
set f [open [file join $root data tuxracer_init.tcl] r]
set text [read $f]; close $f
set start [string first "# Set Up Music" $text]
set end [string first "# Set Up Sounds" $text]
if {$start < 0 || $end <= $start} {error "Music setup section missing"}
set music_setup [string range $text $start [expr {$end - 1}]]
proc tux_load_music {name path} {
    lappend ::loads [list $name $path]
    if {$name eq "racing"} {return $::first}
    if {$name eq "racing_alt"} {return $::second}
    return 1
}
proc tux_bind_music {context name loop} {lappend ::bindings [list $context $name $loop]}
foreach {first second} {1 1 1 0 0 1 0 0} {
    set loads {}; set bindings {}
    eval $music_setup
    foreach {enabled prefix music} [list $first "" racing $second _alt racing_alt] {
        foreach ctx {intro racing paused} {
            set binding [list ${ctx}${prefix} $music -1]
            if {([lsearch -exact $bindings $binding] >= 0) != $enabled} {
                error "Incorrect music binding: $binding (first=$first second=$second)"
            }
        }
    }
    if {[lsearch -exact $loads [list racing_alt music/race2-jt.it]] < 0} {
        error "Second original music file was not requested"
    }
}
puts "Race music Tcl bindings and missing-track fallback setup passed"
