# Test WAV priority, tracker fallback, bindings and independent missing tracks.
set root [file normalize [file join [file dirname [info script]] ..]]
set f [open [file join $root data tuxracer_init.tcl] r]
set text [read $f]; close $f
set start [string first "# Set Up Music" $text]
set end [string first "# Set Up Sounds" $text]
if {$start < 0 || $end <= $start} {error "Music setup section missing"}
set music_setup [string range $text $start [expr {$end - 1}]]
cd [file join $root data]
proc tux_load_music {name path} {
    lappend ::loads [list $name $path]
    set ext [file extension $path]
    if {$::scenario eq "wav_error" && $ext eq ".wav"} {error "simulated WAV error"}
    if {$::scenario eq "wav_failure" && $ext eq ".wav"} {return 0}
    if {$name eq "racing" && !$::first} {return 0}
    if {$name eq "racing_alt" && !$::second} {return 0}
    return 1
}
proc tux_bind_music {context name loop} {lappend ::bindings [list $context $name $loop]}
foreach scenario {wav_success wav_failure wav_error} {
    foreach {first second} {1 1 1 0 0 1 0 0} {
        set loads {}; set bindings {}
        eval $music_setup
        foreach {enabled prefix music} [list $first "" racing $second _alt racing_alt] {
            foreach ctx {intro racing paused} {
                set binding [list ${ctx}${prefix} $music -1]
                if {([lsearch -exact $bindings $binding] >= 0) != $enabled} {
                    error "Incorrect music binding: $binding ($scenario first=$first second=$second)"
                }
            }
        }
        set variant_binding [list start_screen_revamp start_screen_revamp -1]
        if {([lsearch -exact $bindings $variant_binding] >= 0) != ($scenario eq "wav_success")} {
            error "Incorrect menu variant binding in $scenario"
        }
        foreach n {1 2 3} {
            set name racing_remix$n
            foreach ctx {intro racing paused} {
                set binding [list ${ctx}_remix$n $name -1]
                set should_bind [expr {$scenario eq "wav_success"}]
                if {([lsearch -exact $bindings $binding] >= 0) != $should_bind} {
                    error "Incorrect remix binding $binding in $scenario"
                }
            }
        }
        foreach {name base} {start_screen start1-jt options_screen options1-jt racing race1-jt racing_alt race2-jt game_over wonrace1-jt} {
            set wav [lsearch -exact $loads [list $name music/$base.wav]]
            set tracker [lsearch -exact $loads [list $name music/$base.it]]
            if {$wav < 0} {error "$scenario did not request $name WAV"}
            set track_enabled [expr {$name ne "racing" || $first}]
            if {$name eq "racing_alt"} {set track_enabled $second}
            set expect_it [expr {$scenario ne "wav_success" || !$track_enabled}]
            if {($tracker >= 0) != $expect_it || ($tracker >= 0 && $tracker < $wav)} {
                error "$scenario wrong fallback order for $name: $loads"
            }
        }
        foreach b {{splash_screen start_screen -1} {start_screen start_screen -1} {credits_screen options_screen -1} {game_over game_over 1}} {
            if {[lsearch -exact $bindings $b] < 0} {error "Missing binding $b"}
        }
    }
}
# Simulate a missing WAV and then both files missing without changing assets.
rename file real_file
proc file {subcmd args} {
    if {$subcmd eq "isfile" && [lindex $args 0] in $::hidden_files} {return 0}
    return [uplevel 1 [list real_file $subcmd {*}$args]]
}
set scenario wav_success; set first 1; set second 1
set loads {}; set hidden_files {music/race1-jt.wav}
if {![load_music_with_tracker_fallback racing race1-jt] || $loads ne {{racing music/race1-jt.it}}} {
    error "Missing WAV did not fall back directly to tracker"
}
set loads {}; set hidden_files {music/race1-jt.wav music/race1-jt.it}
if {[load_music_with_tracker_fallback racing race1-jt] || [llength $loads] != 0} {
    error "Missing both formats should leave track unbound"
}
puts "WAV preference, tracker fallback, errors and music bindings passed"
