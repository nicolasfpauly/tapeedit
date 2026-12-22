// HK Workshop 447:54. Build with clang -framework CoreGraphics -framework CoreFoundation -framework CoreText.
#include <CoreGraphics/CoreGraphics.h>
#include <CoreText/CoreText.h>
#include <stdio.h>
#include <stdlib.h>
static void draw(CGContextRef c,int mode){
 if(mode==0){ // Guides
 CGContextSaveGState(c);
 
 CGContextConcatCTM(c,CGAffineTransformMake(1,0,0,1,50.81645202636719,10.0821533203125));
 CGContextSetLineWidth(c,2.3428125381469727);CGContextSetLineCap(c,1);CGContextSetLineJoin(c,1);
 CGContextSetRGBStrokeColor(c,0.3960784375667572,0.3960784375667572,0.4745098054409027,0.5);
 CGContextMoveToPoint(c,0,9.21603012084961);
 CGContextAddCurveToPoint(c,0.137424498796463,5.9006640911102295,1.0306836366653442,2.7570791244506836,2.5079970359802246,0);
 CGContextMoveToPoint(c,4.4405293464660645,23.602657318115234);
 CGContextAddLineToPoint(c,3.1607635021209717,21.575647354125977);
 CGContextMoveToPoint(c,209.0128936767578,23.21615219116211);
 CGContextAddCurveToPoint(c,210.82517910003662,20.690977096557617,212.11353361606598,17.78788423538208,212.7061767578125,14.635709762573242);
 CGContextDrawPath(c,kCGPathStroke);CGContextRestoreGState(c);}
 if(mode==0){ // Bande
 CGContextSaveGState(c);
 
 CGContextConcatCTM(c,CGAffineTransformMake(1,0,0,1,37.985626220703125,11.963134765625));
 CGContextSetLineWidth(c,2.3428125381469727);CGContextSetLineCap(c,0);CGContextSetLineJoin(c,1);
 CGContextSetRGBStrokeColor(c,0.3960784375667572,0.3960784375667572,0.4745098054409027,1);
 CGContextMoveToPoint(c,0,0);
 CGContextAddLineToPoint(c,12.694587707519531,13.012380599975586);
 CGContextMoveToPoint(c,23.8173828125,15.863938331604004);
 CGContextAddLineToPoint(c,49.601654052734375,5.8147735595703125);
 CGContextMoveToPoint(c,66.51437377929688,3.950953960418701);
 CGContextAddLineToPoint(c,111.86235809326172,16.765789031982422);
 CGContextDrawPath(c,kCGPathStroke);CGContextRestoreGState(c);}
 if(mode==0){ // Bande
 CGContextSaveGState(c);
 
 CGContextConcatCTM(c,CGAffineTransformMake(-1,0,0,1,273,9));
 CGContextSetLineWidth(c,2.3428125381469727);CGContextSetLineCap(c,0);CGContextSetLineJoin(c,1);
 CGContextSetRGBStrokeColor(c,0.3960784375667572,0.3960784375667572,0.4745098054409027,1);
 CGContextMoveToPoint(c,0,0);
 CGContextAddLineToPoint(c,6.5,11.5);
 CGContextMoveToPoint(c,14.5,14);
 CGContextAddLineToPoint(c,40.739288330078125,8.777908325195312);
 CGContextMoveToPoint(c,57.652008056640625,6.914088726043701);
 CGContextAddLineToPoint(c,102.99999237060547,19.728923797607422);
 CGContextDrawPath(c,kCGPathStroke);CGContextRestoreGState(c);}
 if(mode==0){ // Guide G
 CGContextSaveGState(c);
 
 CGContextConcatCTM(c,CGAffineTransformMake(1,0,0,1,51,19.968017578125));
 CGContextSetLineWidth(c,2.3428125381469727);CGContextSetLineCap(c,0);CGContextSetLineJoin(c,0);
 CGContextSetRGBStrokeColor(c,1,1,1,1);
 CGContextAddEllipseInRect(c,CGRectMake(0,0,11.440589904785156,11.440589904785156));
 CGContextDrawPath(c,kCGPathStroke);CGContextRestoreGState(c);}
 if(mode==0){ // Guide D
 CGContextSaveGState(c);
 
 CGContextConcatCTM(c,CGAffineTransformMake(1,0,0,1,255.76797485351562,12.1864013671875));
 CGContextSetLineWidth(c,2.3428125381469727);CGContextSetLineCap(c,0);CGContextSetLineJoin(c,0);
 CGContextSetRGBStrokeColor(c,1,1,1,1);
 CGContextAddEllipseInRect(c,CGRectMake(0,0,11.440589904785156,11.440589904785156));
 CGContextDrawPath(c,kCGPathStroke);CGContextRestoreGState(c);}
 if(mode==0){ // Galet G
 CGContextSaveGState(c);
 
 CGContextConcatCTM(c,CGAffineTransformMake(1,0,0,1,86.6788330078125,12.5556640625));
 CGContextSetLineWidth(c,2.3428125381469727);CGContextSetLineCap(c,0);CGContextSetLineJoin(c,0);
 CGContextSetRGBStrokeColor(c,1,1,1,1);
 CGContextAddEllipseInRect(c,CGRectMake(0,0,19.85784149169922,19.85784149169922));
 CGContextDrawPath(c,kCGPathStroke);CGContextRestoreGState(c);}
 if(mode==0){ // Point
 CGContextSaveGState(c);
 
 CGContextConcatCTM(c,CGAffineTransformMake(1,0,0,1,93.45558166503906,19.3323974609375));
 CGContextSetLineWidth(c,0.918749988079071);CGContextSetLineCap(c,0);CGContextSetLineJoin(c,0);
 CGContextSetRGBFillColor(c,1,1,1,1);
 CGContextAddEllipseInRect(c,CGRectMake(0,0,6.304348945617676,6.304348945617676));
 CGContextDrawPath(c,kCGPathFill);CGContextRestoreGState(c);}
 if(mode==0){ // Galet D
 CGContextSaveGState(c);
 
 CGContextConcatCTM(c,CGAffineTransformMake(1,0,0,1,213.02896118164062,13.0023193359375));
 CGContextSetLineWidth(c,2.3428125381469727);CGContextSetLineCap(c,0);CGContextSetLineJoin(c,0);
 CGContextSetRGBStrokeColor(c,1,1,1,1);
 CGContextAddEllipseInRect(c,CGRectMake(0,0,19.85784149169922,19.85784149169922));
 CGContextDrawPath(c,kCGPathStroke);CGContextRestoreGState(c);}
 if(mode==0){ // Diagonale
 CGContextSaveGState(c);
 
 CGContextConcatCTM(c,CGAffineTransformMake(1,0,0,1,219.47931671142578,19.4527587890625));
 CGContextSetLineWidth(c,2.3428125381469727);CGContextSetLineCap(c,1);CGContextSetLineJoin(c,1);
 CGContextSetRGBStrokeColor(c,1,1,1,1);
 CGContextMoveToPoint(c,0,6.957115650177002);
 CGContextAddLineToPoint(c,6.957115650177002,0);
 CGContextDrawPath(c,kCGPathStroke);CGContextRestoreGState(c);}
 if(mode==0){ // Corps
 CGContextSaveGState(c);
 
 CGContextConcatCTM(c,CGAffineTransformMake(1,0,0,1,149.16944885253906,11.4906005859375));
 CGContextSetLineWidth(c,2.3428125381469727);CGContextSetLineCap(c,1);CGContextSetLineJoin(c,0);
 CGContextSetRGBStrokeColor(c,1,1,1,1);
 CGContextMoveToPoint(c,0,0);
 CGContextAddLineToPoint(c,21.120426177978516,0);
 CGContextAddLineToPoint(c,21.120426177978516,17.02345996734151);
 CGContextAddCurveToPoint(c,14.043065226675488,18.059869791444545,7.002923167349316,18.059869791444545,0,17.02345996734151);
 CGContextAddLineToPoint(c,0,0);
 CGContextClosePath(c);
 CGContextDrawPath(c,kCGPathStroke);CGContextRestoreGState(c);}
 if(mode==0){ // Repère
 CGContextSaveGState(c);
 
 CGContextConcatCTM(c,CGAffineTransformMake(1,0,0,1,159.67383575439453,20.50048828125));
 CGContextSetLineWidth(c,2.3428125381469727);CGContextSetLineCap(c,1);CGContextSetLineJoin(c,1);
 CGContextSetRGBStrokeColor(c,1,1,1,1);
 CGContextMoveToPoint(c,0,8.795167922973633);
 CGContextAddLineToPoint(c,0,0);
 CGContextDrawPath(c,kCGPathStroke);CGContextRestoreGState(c);}
 if(mode==2||mode==3){ // Métronome
 CGContextSaveGState(c);
 
 CGContextConcatCTM(c,CGAffineTransformMake(1,0,0,1,290,12));
 CGContextSetLineWidth(c,2.380000114440918);CGContextSetLineCap(c,1);CGContextSetLineJoin(c,1);
 CGContextSetRGBStrokeColor(c,1,1,1,1);
 CGContextMoveToPoint(c,0,18.700000762939453);
 CGContextAddLineToPoint(c,8.5,0);
 CGContextAddLineToPoint(c,17,18.700000762939453);
 CGContextAddLineToPoint(c,0,18.700000762939453);
 CGContextClosePath(c);
 CGContextDrawPath(c,kCGPathStroke);CGContextRestoreGState(c);}
 if(mode==2||mode==3){ // Pendule
 CGContextSaveGState(c);
 if(mode==3){CGContextTranslateCTM(c,597,0);CGContextScaleCTM(c,-1,1);}
 CGContextConcatCTM(c,CGAffineTransformMake(1,0,0,1,291.6999969482422,13.699951171875));
 CGContextSetLineWidth(c,2.5500001907348633);CGContextSetLineCap(c,1);CGContextSetLineJoin(c,1);
 CGContextSetRGBStrokeColor(c,1,0.22745098173618317,0.364705890417099,1);
 CGContextMoveToPoint(c,6.800000190734863,15.300000190734863);
 CGContextAddLineToPoint(c,0,0);
 CGContextDrawPath(c,kCGPathStroke);CGContextRestoreGState(c);}
 if(mode==1){ // Boucle
 CGContextSaveGState(c);
 
 CGContextConcatCTM(c,CGAffineTransformMake(1,0,0,1,10,18.35595703125));
 CGContextSetLineWidth(c,1.7134442329406738);CGContextSetLineCap(c,2);CGContextSetLineJoin(c,1);
 CGContextSetRGBStrokeColor(c,0,0.929411768913269,0.5843137502670288,1);
 CGContextMoveToPoint(c,13.49337349169711,0);
 CGContextAddLineToPoint(c,17.99116329387304,0);
 CGContextAddCurveToPoint(c,20.98969059462624,0,23.34567642211914,2.3559858451319995,23.34567642211914,5.354513168334961);
 CGContextAddCurveToPoint(c,23.34567642211914,8.353040491537921,20.98969059462624,10.709026336669922,17.99116329387304,10.709026336669922);
 CGContextAddLineToPoint(c,5.3545131282461025,10.709026336669922);
 CGContextAddCurveToPoint(c,2.3559858274929018,10.709026336669922,0,8.353040491537921,0,5.354513168334961);
 CGContextAddCurveToPoint(c,0,2.3559858451319995,2.3559858274929018,0,5.3545131282461025,0);
 CGContextDrawPath(c,kCGPathStroke);CGContextRestoreGState(c);}
 if(mode==1){ // Flèche
 CGContextSaveGState(c);
 
 CGContextConcatCTM(c,CGAffineTransformMake(1,0,0,1,18.995582580566406,16));
 CGContextSetLineWidth(c,1.7134442329406738);CGContextSetLineCap(c,2);CGContextSetLineJoin(c,1);
 CGContextSetRGBFillColor(c,0,0.929411768913269,0.5843137502670288,1);
 CGContextSetRGBStrokeColor(c,0,0.929411768913269,0.5843137502670288,1);
 CGContextMoveToPoint(c,4.2836103439331055,4.926151752471924);
 CGContextAddLineToPoint(c,0,2.3559857206564696);
 CGContextAddLineToPoint(c,4.2836103439331055,0);
 CGContextAddLineToPoint(c,4.2836103439331055,4.926151752471924);
 CGContextClosePath(c);
 CGContextDrawPath(c,kCGPathFillStroke);CGContextRestoreGState(c);}
}
int main(int argc,char**argv){
 if(argc!=2)return 2;
 CGDataProviderRef dp=CGDataProviderCreateWithFilename(argv[1]);
 CGFontRef font=CGFontCreateWithDataProvider(dp);
 CGColorSpaceRef space=CGColorSpaceCreateDeviceRGB();
 int widths[]={320,376,400};
 for(int k=0;k<3;k++){
  int w=widths[k],h=w/8;
  for(int m=0;m<4;m++){
   uint8_t *pixels=calloc(w*h,4);
   CGContextRef c=CGBitmapContextCreate(pixels,w,h,8,w*4,space,kCGImageAlphaPremultipliedLast|kCGBitmapByteOrder32Big);
   CGContextTranslateCTM(c,0,h);CGContextScaleCTM(c,w/320.,-w/320.);
   draw(c,m);printf("static const uint16_t panel%d_%d[]={\n",w,m);
   for(int x=0;x<w;x++)for(int y=0;y<h;y++){
    uint8_t*p=pixels+(y*w+x)*4;
    int v=(p[0]>>3)<<11|(p[1]>>2)<<5|(p[2]>>3);
    if(v)printf("%d,%d,\n",x*64+y,v);
   }
   puts("0,0};");CGContextRelease(c);free(pixels);
  }
  printf("static const uint16_t *const panels%d[]={panel%d_0,panel%d_1,panel%d_2,panel%d_3};\n",w,w,w,w,w);
  CTFontRef ct=CTFontCreateWithGraphicsFont(font,14.348*w/320,0,0);
  printf("static const uint8_t speed%d[][321]={\n",w);
  for(int j=0;j<13;j++){
   UniChar ch="0123456789.xT"[j];CGGlyph glyph;
   CTFontGetGlyphsForCharacters(ct,&ch,&glyph,1);
   CGSize adv;CTFontGetAdvancesForGlyphs(ct,kCTFontOrientationHorizontal,&glyph,&adv,1);
   uint8_t data[320]={0};
   CGContextRef c=CGBitmapContextCreate(data,16,20,8,16,NULL,kCGImageAlphaOnly);
   CGPoint pt={1,20-12*w/320.};CTFontDrawGlyphs(ct,&glyph,&pt,1,c);
   printf("{%d,",(int)(adv.width+.5));for(int i=0;i<320;i++)printf("%d,",data[i]);puts("},");CGContextRelease(c);
  }puts("};");CFRelease(ct);
 }
}

