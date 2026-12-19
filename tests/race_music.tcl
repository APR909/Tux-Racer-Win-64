# Test remastered OGG priority, WAV/tracker fallback, bindings and missing files.
set root [file normalize [file join [file dirname [info script]] ..]]
set f [open [file join $root data tuxracer_init.tcl] r]
set text [read $f]; close $f
set start [string first "# Set Up Music" $text]
set end [string first "# Set Up Sounds" $text]
if {$start < 0 || $end <= $start} {error "Music setup section missing"}
set music_setup [string range $text $start [expr {$end - 1}]]
cd [file join $root data]

set ::loads {}
set ::bindings {}
set ::hidden_files {}
set ::failed_paths {}
set ::error_paths {}
set ::first 1
set ::second 1
rename file real_file
proc file {subcmd args} {
    if {$subcmd eq "isfile" && [lsearch -exact $::hidden_files [lindex $args 0]] >= 0} {
        return 0
    }
    return [uplevel 1 [list real_file $subcmd {*}$args]]
}
proc tux_load_music {name path} {
    lappend ::loads [list $name $path]
    if {[lsearch -exact $::error_paths $path] >= 0} {error "simulated decoder error"}
    if {[lsearch -exact $::failed_paths $path] >= 0} {return 0}
    if {$name eq "racing" && !$::first} {return 0}
    if {$name eq "racing_alt" && !$::second} {return 0}
    return 1
}
proc tux_bind_music {context name loop} {lappend ::bindings [list $context $name $loop]}

# Exercise each enabled/disabled original race track with the real startup Tcl.
foreach {first second} {1 1 1 0 0 1 0 0} {
    set ::first $first
    set ::second $second
    set ::loads {}
    set ::bindings {}
    set ::hidden_files {}
    set ::failed_paths {}
    set ::error_paths {}
    eval $music_setup

    foreach {enabled prefix music} [list $first "" racing $second _alt racing_alt] {
        foreach ctx {intro racing paused} {
            set binding [list ${ctx}${prefix} $music -1]
            if {([lsearch -exact $bindings $binding] >= 0) != $enabled} {
                error "Incorrect music binding: $binding (first=$first second=$second)"
            }
        }
    }
    if {[lsearch -exact $bindings {start_screen_revamp start_screen_revamp -1}] < 0} {
        error "Revamp menu theme was not bound"
    }
    foreach n {1 2 3} {
        set name racing_remix$n
        foreach ctx {intro racing paused} {
            set binding [list ${ctx}_remix$n $name -1]
            if {[lsearch -exact $bindings $binding] < 0} {
                error "Incorrect remix binding $binding"
            }
        }
    }

    foreach {name base enabled} [list \
        start_screen start1-jt 1 \
        options_screen options1-jt 1 \
        racing race1-jt $first \
        racing_alt race2-jt $second \
        game_over wonrace1-jt 1] {
        set master_path "music/${base}-remastered.ogg"
        set wav_path "music/${base}.wav"
        set tracker_path "music/${base}.it"
        set master [lsearch -exact $loads [list $name $master_path]]
        set wav [lsearch -exact $loads [list $name $wav_path]]
        set tracker [lsearch -exact $loads [list $name $tracker_path]]
        if {$master < 0} {error "Did not try OGG master for $name"}
        if {$enabled} {
            if {$wav >= 0 || $tracker >= 0} {error "Loaded fallback despite working OGG master for $name: $loads"}
        } elseif {$wav <= $master || $tracker <= $wav} {
            error "Failed track did not fall back OGG -> WAV -> tracker for $name: $loads"
        }
    }
    foreach binding {{splash_screen start_screen -1} {start_screen start_screen -1} {credits_screen options_screen -1} {game_over game_over 1}} {
        if {[lsearch -exact $bindings $binding] < 0} {error "Missing binding $binding"}
    }
}

# Missing, rejected and throwing OGG loads must all reach the WAV fallback.
set ::first 1
set ::second 1
set ::loads {}
set ::hidden_files {music/race1-jt-remastered.ogg}
set ::failed_paths {}
set ::error_paths {}
if {![load_music_with_tracker_fallback racing race1-jt] ||
    $loads ne {{racing music/race1-jt.wav}}} {
    error "Missing remaster did not fall back directly to WAV: $loads"
}
set ::loads {}
set ::hidden_files {}
set ::failed_paths {music/race1-jt-remastered.ogg}
if {![load_music_with_tracker_fallback racing race1-jt] ||
    $loads ne {{racing music/race1-jt-remastered.ogg} {racing music/race1-jt.wav}}} {
    error "Rejected remaster did not fall back to WAV: $loads"
}
set ::loads {}
set ::failed_paths {}
set ::error_paths {music/race1-jt-remastered.ogg}
if {![load_music_with_tracker_fallback racing race1-jt] ||
    $loads ne {{racing music/race1-jt-remastered.ogg} {racing music/race1-jt.wav}}} {
    error "Remaster decoder error did not fall back to WAV: $loads"
}

# Keep the tracker module as the final fallback; no file must fail gracefully.
set ::loads {}
set ::error_paths {}
set ::hidden_files {music/race1-jt-remastered.ogg music/race1-jt.wav}
if {![load_music_with_tracker_fallback racing race1-jt] ||
    $loads ne {{racing music/race1-jt.it}}} {
    error "Missing OGG/WAV did not fall back to tracker: $loads"
}
set ::loads {}
set ::hidden_files {music/race1-jt-remastered.ogg music/race1-jt.wav music/race1-jt.it}
if {[load_music_with_tracker_fallback racing race1-jt] || [llength $loads] != 0} {
    error "Missing all music formats should leave the track unbound: $loads"
}
puts "Original music OGG priority, WAV/tracker fallback and bindings passed"
