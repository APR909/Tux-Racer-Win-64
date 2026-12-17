# Optional Bunny Hill-only visual profile. Executed from the course directory
# after the original course initialization; physics and course maps are intact.
# Keep the original texture bound if an optional image is not present.
if {[file isfile remaster/snow.rgb]} {
    tux_snow_tex remaster/snow.rgb
}
if {[file isfile remaster/ice.rgb]} {
    tux_ice_tex remaster/ice.rgb
}

# Keep cloudy and night conditions unchanged. The sunny adjustment is small
# and preserves the original light direction, specular settings, sky and fog.
if {[tux_get_race_conditions] eq "sunny"} {
    tux_course_light 0 -ambient {0.46 0.54 0.76 1.0} -diffuse {1.0 0.92 1.0 1.0}
}
