#include <stdlib.h>
#include <assert.h>
#include "../src/menu_title_logic.h"
#include "../src/menu_title_mesh.h"
#define PI 3.141592653589793
int main(void)
{
    int screens[][2] = {{640,480}, {800,600}, {1280,720}, {1024,768}, {1920,1080}};
    unsigned i;
    int t;
    assert(sizeof(title_edges)/sizeof(title_edges[0]) > 1000);
    for (i=0; i<sizeof(title_edges)/sizeof(title_edges[0]); ++i) {
        const title_edge_t *e=&title_edges[i];
        assert(e->x1>=0 && e->x1<=256 && e->x2>=0 && e->x2<=256);
        assert(e->y1>=0 && e->y1<=128 && e->y2>=0 && e->y2<=128);
        assert(abs(e->x1-e->x2)+abs(e->y1-e->y2)==1);
        assert(abs(e->nx)+abs(e->ny)==1);
    }
    for (i=0; i<sizeof(screens)/sizeof(screens[0]); ++i) {
        int w=screens[i][0], h=screens[i][1];
        menu_title_pose_t still=menu_title_pose(w,h,123.0,0);
        menu_title_pose_t main_pose=menu_title_main_pose(w,h,0,0);
        int button_top=(int)(0.4*h-115)+230;
        if (button_top > h-128) button_top=h-128;
        assert(menu_title_subtitle_y(h, main_pose) >= button_top + 4);
        assert(splash_title_subtitle_y(h, still) > h*.24 + 30);
        assert(still.roll==0 && still.pitch==0 && still.yaw==20 && still.glow==0 && still.depth>0);
        for (t=0; t<1000; ++t) {
            menu_title_pose_t p=menu_title_pose(w,h,t*.04,1);
            double roll=p.roll*PI/180, yaw=p.yaw*PI/180, pitch=p.pitch*PI/180;
            int ix,iy,iz;
            int box_top=(int)(0.4*h-115)+230;
            if (box_top > h-128) box_top=h-128;
            assert(p.width>=256 && p.width<=384 && p.height==p.width/2);
            assert(p.roll>=-3 && p.roll<=3 && p.yaw>=6 && p.yaw<=34);
            assert(p.pitch>=-4 && p.pitch<=4 && p.depth==p.width*.12);
            assert(p.glow>=.14 && p.glow<=.32);
            for (ix=-1; ix<=1; ix+=2) for (iy=-1; iy<=1; iy+=2) for (iz=-1; iz<=1; iz+=2) {
                double x=ix*p.width/2, y=iy*p.height/2, z=iz*p.depth/2;
                double y1=y*cos(pitch)-z*sin(pitch), z1=y*sin(pitch)+z*cos(pitch);
                double x2=x*cos(yaw)+z1*sin(yaw);
                double xx=x2*cos(roll)-y1*sin(roll), yy=x2*sin(roll)+y1*cos(roll);
                assert(w/2+xx>=0 && w/2+xx<=w);
                assert(h-p.height/2-20+yy<=h && h-p.height/2-20+yy>box_top);
            }
        }
    }
    return 0;
}
