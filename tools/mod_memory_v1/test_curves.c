#define KF4_ANALOG_HOST_TEST 1
#include "analog.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* Test all rows, non-sequential cache changes and exact interpolation.
 * Output binary Q15 samples only; Python verifies their frozen SHA-256. */
int main(void) {
    int row,i,j,pass,idx;
    u16 expected[257];
    const u16 *v;
    f32 x,a,b,scaled,fraction;
    for(pass=0;pass<2;pass++) {
        for(j=0;j<51;j++) {
            row=pass ? (j*19+7)%51 : j;
            KF4Analog_SetSetting(SET_CURVE,50+row*5);
            v=camera_curve_get(row);
            memcpy(expected,v,sizeof(expected));
            assert(v[0]==0 && v[256]==32767);
            for(i=0;i<=256;i++) {
                if(i) assert(v[i]>=v[i-1]);
                if(!pass) { putchar(v[i]&255); putchar(v[i]>>8); }
            }
            for(i=0;i<=65536;i++) {
                x=(f32)i/65536.0f;
                a=curve_response(x);
                if(x<=0.0f) b=0.0f;
                else if(x>=1.0f) b=1.0f;
                else {
                    scaled=x*256.0f; idx=(int)scaled;
                    fraction=scaled-(f32)idx;
                    b=((f32)expected[idx]+fraction*(f32)(expected[idx+1]-expected[idx]))/32767.0f;
                }
                assert(memcmp(&a,&b,sizeof(a))==0);
            }
            assert(!memcmp(expected,camera_curve_cache,sizeof(expected)));
        }
    }
    return ferror(stdout)?1:0;
}
