# Run from any directory: tclsh tests/course_metadata.tcl
set root [file normalize [file join [file dirname [info script]] ..]]
set f [open [file join $root data courses course_idx.tcl] r]
set index [read $f]
close $f
# Load only the metadata procedure; the remainder requires game commands.
set marker "\nset cwd \[pwd\]"
set end [string first $marker $index]
if {$end < 0} {error "course index marker not found"}
eval [string range $index 0 [expr {$end - 1}]]
proc assert {condition message} {
    if {![uplevel 1 [list expr $condition]]} {error $message}
}
set old [pwd]
set temp [file normalize [file join [expr {[info exists ::env(TEMP)] ? $::env(TEMP) : "/tmp"}] "tux-metadata-[pid]"]]
file mkdir $temp
cd $temp
proc write_course {content} {
    set f [open course.tcl w]
    puts $f $content
    close $f
}
set before [llength [file channels]]
write_course {tux_course_name "Safe Course"
tux_course_author {A Developer}
tux_par_time 42.5}
for {set i 0} {$i < 100} {incr i} {
    assert {[get_course_info] eq [list "Safe Course" "A Developer" 42.5]} "valid metadata"
}
assert {[llength [file channels]] == $before} "file handles leaked"
write_course {tux_course_name "[set ::executed 1]"
tux_course_author Author}
unset -nocomplain ::executed
assert {[llength [get_course_info]] == 3} "literal metadata"
assert {![info exists ::executed]} "metadata executed Tcl"
write_course {tux_course_name Test
tux_course_author Author
tux_par_time invalid}
assert {[get_course_info] eq {}} "invalid time accepted"
write_course {tux_course_name Test}
assert {[get_course_info] eq {}} "missing author accepted"
file delete course.tcl
assert {[get_course_info] eq {}} "missing file accepted"
foreach course [glob -directory [file join $root data courses contrib] -types d *] {
    cd $course
    assert {[llength [get_course_info]] == 3} "bundled course rejected: $course"
}
cd $old
file delete -force $temp
puts "Course metadata tests passed"
