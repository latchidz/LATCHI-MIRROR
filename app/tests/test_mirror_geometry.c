/* LATCHI Mirror modifications, Apache-2.0. */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "mirror_geometry.h"
static int checks;
#define CHECK(x) do { assert(x); ++checks; } while(0)
static bool near(float a,float b) { return fabsf(a-b)<.1f; }
int main(void) {
 struct sc_mirror_rect r;
 CHECK(sc_mirror_compute_rect(1920,1080,1080,2400,SC_MIRROR_FIT,&r));
 CHECK(near(r.w,486));CHECK(near(r.h,1080));CHECK(near(r.x,717));CHECK(near(r.y,0));
 CHECK(sc_mirror_compute_rect(1920,1080,1080,2400,SC_MIRROR_FILL,&r));
 CHECK(near(r.w,1920));CHECK(r.h>1080);CHECK(near(r.x,0));CHECK(r.y<0);
 CHECK(sc_mirror_compute_rect(1366,768,2400,1080,SC_MIRROR_FILL,&r));
 CHECK(r.w>=1366);CHECK(r.h>=768);CHECK(near(r.w/r.h,2400.f/1080));
 /* Screen center must map back to the phone center even with a crop. */
 CHECK(near((683-r.x)*2400/r.w,1200));CHECK(near((384-r.y)*1080/r.h,540));
 CHECK(sc_mirror_compute_rect(1366,768,1080,2400,SC_MIRROR_STRETCH,&r));
 CHECK(near(r.x,0)&&near(r.y,0)&&near(r.w,1366)&&near(r.h,768));
 CHECK(!sc_mirror_compute_rect(0,768,1080,2400,SC_MIRROR_FIT,&r));
 CHECK(!sc_mirror_compute_rect(1366,0,1080,2400,SC_MIRROR_FIT,&r));
 CHECK(!sc_mirror_compute_rect(1366,768,-1,2400,SC_MIRROR_FIT,&r));
 CHECK(!sc_mirror_compute_rect(NAN,768,1080,2400,SC_MIRROR_FIT,&r));
 CHECK(!sc_mirror_compute_rect(1366,INFINITY,1080,2400,SC_MIRROR_FIT,&r));
 CHECK(!sc_mirror_compute_rect(1366,768,1080,2400,SC_MIRROR_FIT,NULL));
 for(int mode=0;mode<3;++mode)for(int w=320;w<=3840;w+=320) {
  CHECK(sc_mirror_compute_rect(w,768,1080,2400,mode,&r));
  CHECK(isfinite(r.x)&&isfinite(r.y)&&r.w>0&&r.h>0);
  if(mode==SC_MIRROR_FIT)CHECK(r.w<=w+.1f&&r.h<=768.1f);
  if(mode==SC_MIRROR_FILL)CHECK(r.w>=w-.1f&&r.h>=767.9f);
 }
 printf("geometry: %d checks PASS\n",checks);return 0;
}
