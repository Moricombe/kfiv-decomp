/* Host-only test; not part of the PS2 build. */
#define KF4_ANALOG_HOST_TEST 1
#include "analog.c"
#include <stdio.h>
#include <assert.h>

int main(void) {
    int x,y,i;
    f32 err=0.0f, curve_err=0.0f, last=0.0f;
    u8 drove=0;
    for(i=0;i<=10000;i++) {
        f32 t=(f32)i/10000.0f;
        f32 c=curve_response(t);
        f32 e=fabsf(c-powf(t,1.35f));
        assert(c>=last && c>=0.0f && c<=1.0f);
        if(e>curve_err) curve_err=e;
        last=c;
    }
    for(x=0;x<256;x++) for(y=0;y<256;y++) {
        AnalogStick a=shape_stick((u8)x,(u8)y,0);
        AnalogStick b=shape_stick((u8)x,(u8)y,1);
        AnalogStick walk=walk_for(a,1.0f);
        f32 rx=((f32)x-128.0f)/127.0f, ry=((f32)y-128.0f)/127.0f;
        f32 m=sqrtf(rx*rx+ry*ry), t=(m-0.15f)/0.85f;
        f32 angle=atan2f(fabsf(walk.y),fabsf(walk.x));
        f32 e=fabsf(walk.x*cosf(angle)-a.x)+fabsf(walk.y*sinf(angle)+a.y);
        AnalogStick target, raw, actual, zero, next;
        target.x=a.x*19.2f; target.y=-a.y*19.2f;
        raw=movement_encode(target); actual=movement_decode(raw.x,raw.y);
        assert(fabsf(actual.x-target.x)+fabsf(actual.y-target.y)<0.00002f);
        zero.x=zero.y=0.0f; next=movement_approach(zero,target,2.4f,1.2f);
        assert(fabsf(hypotf(next.x,next.y)-fminf(hypotf(target.x,target.y),2.4f))<0.00002f);
        next=movement_approach(target,zero,2.4f,1.2f);
        assert(fabsf(hypotf(next.x,next.y)-fmaxf(hypotf(target.x,target.y)-1.2f,0.0f))<0.00002f);
        if(t<0.0f) t=0.0f;
        if(t>1.0f) t=1.0f;
        assert(fabsf(hypotf(a.x,a.y)-t)<0.000002f);
        assert(fabsf(hypotf(b.x,b.y)-powf(t,1.35f))<0.0001f);
        assert(e<0.000002f);
        if(e>err) err=e;
    }
    assert(axis_bits(-0.5f,1,2)==1 && axis_bits(0.5f,1,2)==2 && axis_bits(0,1,2)==0);
    assert(view_speed(0.5f,2.0f,0.0f,1,1,DROVE_TURN,&drove)==1.0f);
    assert(view_speed(0.0f,2.0f,0.8f,1,0,DROVE_TURN,&drove)==0.0f && drove==0);
    assert(view_speed(0.0f,2.0f,0.8f,1,1,DROVE_TURN,&drove)==0.8f);
    /* Full selectable curve range: monotonic, bounded and close to pow. */
    for(x=50;x<=300;x+=5) {
        last=0.0f;KF4Analog_SetSetting(SET_CURVE,x);
        for(i=0;i<=10000;i++) {
            f32 t=(f32)i/10000.0f, c=curve_response(t);
            assert(c>=last && c>=0.0f && c<=1.0f);
            assert(fabsf(c-powf(t,(f32)x/100.0f))<0.016f);last=c;
        }
    }
    KF4Analog_SetSetting(SET_CURVE,135);
    for(x=0;x<=30;x++) {
        KF4Analog_SetSetting(SET_LS_DZ,x);KF4Analog_SetSetting(SET_RS_DZ,30-x);
        for(y=0;y<256;y++) {
            AnalogStick a=shape_stick((u8)y,128,0),b=shape_stick((u8)y,128,1);
            f32 raw=fabsf(((f32)y-128.0f)/127.0f);
            f32 d=(f32)x/100.0f, r=(f32)(30-x)/100.0f;
            assert((a.x==0.0f)==(raw<=d));assert((b.x==0.0f)==(raw<=r));
            assert(fabsf(a.x)<=1.000001f&&fabsf(b.x)<=1.000001f);
        }
    }
    for(x=0;x<ANALOG_SETTING_COUNT;x++) {
        int v=setting_min[x], j;
        for(j=0;j<100;j++) v=KF4Analog_AdjustSetting(x,v,1);
        if(x!=SET_INVERT) assert(v==setting_max[x]);
        for(j=0;j<100;j++) v=KF4Analog_AdjustSetting(x,v,-1);
        assert(v==setting_min[x]);
        KF4Analog_SetSetting(x,9999);assert(KF4Analog_GetSetting(x)==setting_defaults[x]);
    }
    printf("Analog math OK: 65536 stick pairs; max diagonal error %.8g; max curve error %.8g\n",err,curve_err);
    return 0;
}
