#include <assert.h>
#include "../src/menu_title_logic.h"
int main(void)
{
    int screens[][2] = {{640,480}, {800,600}, {1280,720}, {1024,768}, {1920,1080}};
    unsigned i;
    int t;
    for (i=0; i<sizeof(screens)/sizeof(screens[0]); ++i) {
        int w=screens[i][0], h=screens[i][1];
        menu_title_pose_t still=menu_title_pose(w,h,123.0,0);
        assert(still.angle==0 && still.scale==1 && still.glow==0);
        for (t=0; t<1000; ++t) {
            menu_title_pose_t p=menu_title_pose(w,h,t*.04,1);
            double radians=p.angle*3.141592653589793/180.0;
            double half_y=p.scale*(fabs(sin(radians))*p.width/2 + fabs(cos(radians))*p.height/2);
            double half_x=p.scale*(fabs(cos(radians))*p.width/2 + fabs(sin(radians))*p.height/2);
            double cy=h-p.height/2-8;
            int box_top=(int)(0.4*h-115)+230;
            if (box_top > h-128) box_top=h-128;
            assert(p.width>=256 && p.width<=384 && p.height==p.width/2);
            assert(p.angle>=-1.3 && p.angle<=1.3 && p.scale>=.988 && p.scale<=1.012);
            assert(p.glow>=.08 && p.glow<=.15);
            assert(cy+half_y<=h && cy-half_y>box_top+25 && half_x<w/2);
        }
    }
    return 0;
}
