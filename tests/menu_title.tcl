# The real texture command returns an empty Tcl result on success.
set root [file normalize [file join [file dirname [info script]] ..]]
set f [open [file join $root data tuxracer_init.tcl] r]
set text [read $f]; close $f
set start [string first "# Keep the original binding" $text]
set end [string first "# Tux life icon" $text]
if {$start < 0 || $end <= $start} {error "Menu title setup missing"}
set setup [string range $text $start [expr {$end-1}]]
proc tux_load_texture {args} {
    incr ::load_count
    if {$::fail} {error "simulated texture load error"}
    return ""
}
proc tux_bind_texture {args} {lappend ::bindings $args}
cd [file join $root data]
set load_count 0; set bindings {}; set fail 0
eval $setup
if {$load_count != 1 || $bindings ne {{menu_title_hd menu_title_hd}}} {
    error "HD title was not loaded and bound on success"
}
set load_count 0; set bindings {}; set fail 1
eval $setup
if {$load_count != 1 || [llength $bindings] != 0} {error "Failed load should leave original title"}
cd $root
set load_count 0; set bindings {}; set fail 0
eval $setup
if {$load_count != 0 || [llength $bindings] != 0} {error "Missing asset should leave original title"}
puts "Optional HD logo loads correctly and falls back to original"
