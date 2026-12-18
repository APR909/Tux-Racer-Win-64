#include <assert.h>
#include <stdlib.h>
#include "../src/weather_effects_logic.h"
#include "../src/snowfall_logic.h"
int main(void)
{
    int expected;
    snowfall_point a, b;
    assert(weather_rain_count(0,0)==0);
    assert(weather_rain_count(1,0)==360);
    assert(weather_rain_count(1,1)==650);
    assert(weather_rain_count(1,1) <= 700);
    a=snowfall_position(5, weather_rain_time(0), 2,3,4);
    b=snowfall_position(5, weather_rain_time(.1), 2,3,4);
    assert(a.y != b.y);
    srand(73); expected=rand(); srand(73);
    (void)snowfall_position(1,weather_rain_time(3),0,0,0);
    assert(rand()==expected);
    return 0;
}
