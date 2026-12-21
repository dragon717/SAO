import AppKit
import Foundation

// Transparent credit and caption plates. The game remains responsible for
// every frame underneath, including lighting, timing, and perspective.
let output = URL(fileURLWithPath: CommandLine.arguments[1],isDirectory:true)
let label = CommandLine.arguments[2]
let size = NSSize(width:1920,height:1080)
let pixels = NSBitmapImageRep(bitmapDataPlanes:nil,pixelsWide:1920,pixelsHigh:1080,bitsPerSample:8,
                             samplesPerPixel:4,hasAlpha:true,isPlanar:false,colorSpaceName:.deviceRGB,
                             bytesPerRow:0,bitsPerPixel:0)!
pixels.size = size
let graphics = NSGraphicsContext(bitmapImageRep:pixels)!
NSGraphicsContext.current = graphics
graphics.shouldAntialias = true
let bone = NSColor(srgbRed:0.996,green:0.974,blue:0.912,alpha:1)
let gold = NSColor(srgbRed:0.972,green:0.824,blue:0.574,alpha:1)
let shade = NSShadow()
shade.shadowBlurRadius=11
shade.shadowOffset=NSSize(width:0,height:-2)
shade.shadowColor=NSColor.black.withAlphaComponent(0.71)
func text(_ string:String, font:String, size:CGFloat, spacing:CGFloat, x:CGFloat, y:CGFloat,
          color:NSColor, center:Bool=false){
    let face=NSFont(name:font,size:size) ?? NSFont.systemFont(ofSize:size,weight:.medium)
    let word=NSAttributedString(string:string,attributes:[.font:face,.kern:spacing,.foregroundColor:color,.shadow:shade])
    let left=center ? x-(word.size().width-spacing)*0.5 : x
    word.draw(at:NSPoint(x:left,y:y-word.size().height/2))
}
func darken(_ box:NSRect,alpha:CGFloat){
    let near=NSColor(srgbRed:0.019,green:0.026,blue:0.034,alpha:alpha)
    NSGradient(starting:near,ending:near.withAlphaComponent(0))!.draw(in:box,angle:90)
}
func rule(_ x:CGFloat,_ y:CGFloat,_ width:CGFloat){
    gold.withAlphaComponent(0.85).setFill()
    NSBezierPath(rect:NSRect(x:x,y:y,width:width,height:1.4)).fill()
}
if label=="title" {
    darken(NSRect(x:0,y:0,width:1920,height:490),alpha:0.72)
    text("艾恩葛朗特",font:"Songti SC Bold",size:77,spacing:20,x:960,y:196,color:bone,center:true)
    text("S U P E R   A G E N T   O N L I N E",font:"Baskerville",size:23,spacing:2,x:960,y:115,color:gold,center:true)
    rule(625,115,110)
    rule(1185,115,110)
} else if label=="outro" {
    darken(NSRect(x:0,y:0,width:1920,height:700),alpha:0.76)
    text("起始之层",font:"Songti SC Bold",size:59,spacing:14,x:960,y:196,color:bone,center:true)
    text("A I N C R A D     ·     0 1",font:"Baskerville",size:25,spacing:3,x:960,y:121,color:gold,center:true)
} else if label=="spell" {
    let number=CommandLine.arguments[3], name=CommandLine.arguments[4], sub=CommandLine.arguments[5]
    darken(NSRect(x:0,y:0,width:1920,height:300),alpha:0.64)
    text(number,font:"Baskerville",size:34,spacing:3,x:88,y:126,color:gold)
    rule(89,97,42)
    text(name,font:"Songti SC Bold",size:55,spacing:8,x:159,y:120,color:bone)
    text(sub,font:"Baskerville",size:22,spacing:5,x:162,y:65,color:gold)
} else { fatalError("Unknown title plate") }
graphics.flushGraphics()
let file=output.appendingPathComponent(label+(label=="spell" ? CommandLine.arguments[3]:"")+".png")
try pixels.representation(using:.png,properties:[:])!.write(to:file)
