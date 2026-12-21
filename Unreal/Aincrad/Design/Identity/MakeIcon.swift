// The Apple asset compiler takes three separate 1024px canvases. The original
// logo remains unchanged. Its tip and pommel both need margin for hover motion.
import Foundation
import CoreGraphics
import ImageIO
import UniformTypeIdentifiers

let root=URL(fileURLWithPath: FileManager.default.currentDirectoryPath)
let art=root.appendingPathComponent("Design/Identity")
let catalog=root.appendingPathComponent("Apple/VisionPro/Assets.xcassets")
let stack=catalog.appendingPathComponent("AppIcon.solidimagestack")
let stage=URL(fileURLWithPath: CommandLine.arguments[1], isDirectory:true)
let info:[String:Any]=["author":"xcode","version":1]
let srgb=CGColorSpace(name:CGColorSpace.sRGB)!
let size:CGFloat=1024, full=CGRect(x:0,y:0,width:size,height:size)
let pi=CGFloat.pi
func tile(_ opaque:Bool=false,draw:(CGContext)->Void) -> CGImage {
    let alpha:CGImageAlphaInfo = opaque ? .noneSkipLast : .premultipliedLast
    let c=CGContext(data:nil,width:Int(size),height:Int(size),bitsPerComponent:8,bytesPerRow:4096,space:srgb,bitmapInfo:alpha.rawValue)!
    c.interpolationQuality = .high
    c.setAllowsAntialiasing(true)
    draw(c)
    return c.makeImage()!
}
func save(_ picture:CGImage,_ file:URL) {
    let dest=CGImageDestinationCreateWithURL(file as CFURL,UTType.png.identifier as CFString,1,nil)!
    CGImageDestinationAddImage(dest,picture,nil)
    precondition(CGImageDestinationFinalize(dest))
}
func catalogRecord(_ path:URL,_ values:[String:Any]=[:]) throws {
    try FileManager.default.createDirectory(at:path,withIntermediateDirectories:true)
    var dict=values;dict["info"]=info
    try JSONSerialization.data(withJSONObject:dict,options:[.prettyPrinted,.sortedKeys]).write(to:path.appendingPathComponent("Contents.json"),options:.atomic)
}
func tint(_ rgb:Int,_ alpha:CGFloat = 1)->CGColor {
    CGColor(colorSpace:srgb,components:[CGFloat(rgb>>16)/255,CGFloat((rgb>>8)&255)/255,CGFloat(rgb&255)/255,alpha])!
}
func radial(_ c:CGContext,_ p:CGPoint,_ radius:CGFloat,_ colors:[CGColor],_ stops:[CGFloat]) {
    let g=CGGradient(colorsSpace:srgb,colors:colors as CFArray,locations:stops)!
    c.drawRadialGradient(g,startCenter:p,startRadius:0,endCenter:p,endRadius:radius,options:.drawsAfterEndLocation)
}
let sky=tile(true) { c in
    radial(c,CGPoint(x:384,y:700),825,[tint(0x247acf),tint(0x154994),tint(0x0a2258),tint(0x070f30)],[0,0.36,0.75,1])
    radial(c,CGPoint(x:700,y:66),550,[tint(0x16cef9,0.51),tint(0x0ca9fe,0.16),tint(0x348cff,0)],[0,0.5,1])
}
let chart=tile { c in
    c.translateBy(x:512,y:512)
    c.setLineCap(.round)
    func arc(_ r:CGFloat,_ start:CGFloat,_ end:CGFloat,_ line:CGFloat,_ alpha:CGFloat) {
        c.setStrokeColor(tint(0x8ee9ff,alpha)); c.setLineWidth(line)
        c.addArc(center:.zero,radius:r,startAngle:pi*start,endAngle:pi*end,clockwise:false);c.strokePath()
    }
    // Keep the sky and spell on one continuous opaque back plane.
    for i in 0..<6 {
        c.saveGState()
        c.rotate(by:CGFloat(i)*pi/3+0.075)
        arc(363,0.015,0.254,1.6,0.19)
        c.setStrokeColor(tint(0xbdefff,0.31))
        c.setLineWidth(2.8)
        c.move(to:CGPoint(x:346,y:0));c.addLine(to:CGPoint(x:363,y:9));c.addLine(to:CGPoint(x:376,y:0));c.addLine(to:CGPoint(x:363,y:-9));c.closePath();c.strokePath()
        c.restoreGState()
    }
    for i in 0..<18 {
        let a=CGFloat(i)*2.39996,r=246+CGFloat((i*113)%152)
        let p=CGPoint(x:r*cos(a),y:r*sin(a))
        let w:CGFloat=(i%5==0 ? 3.7 : ((i%2==0) ? 1.6 : 2.3))
        c.setFillColor(tint(0xc9f8ff,CGFloat(3+i%6)/10))
        c.fillEllipse(in:CGRect(x:p.x-w,y:p.y-w,width:2*w,height:2*w))
    }
}
// The ring is rebuilt all the way round, even behind the sword and fin.
// It must remain complete when visionOS shifts the foreground on focus.
let back=tile(true) { c in
    c.draw(sky,in:full)
    c.draw(chart,in:full)
    let center=CGPoint(x:493,y:526)
    let c0=cos(CGFloat(0.197)),s0=sin(CGFloat(0.197))
    func orbit(_ t:CGFloat) -> CGPoint {
        let x=CGFloat(303)*cos(t),y=CGFloat(216)*sin(t)
        return CGPoint(x:center.x+c0*x-s0*y,y:center.y+s0*x+c0*y)
    }
    c.setLineCap(.round)
    for j in 0..<240 {
        let a=CGFloat(j)*pi/120,b=CGFloat(j+1)*pi/120
        let w=3.75+1.8*cos(a*2+0.8)
        c.move(to:orbit(a));c.addLine(to:orbit(b));c.setLineWidth(w+3.5)
        c.setStrokeColor(tint(0xe8a958,0.66));c.strokePath()
        c.move(to:orbit(a));c.addLine(to:orbit(b));c.setLineWidth(w)
        c.setStrokeColor(tint(0xffe8a2,1));c.strokePath()
    }
    func star(_ t:CGFloat,_ extent:CGFloat) {
        let p=orbit(t)
        radial(c,p,extent*1.65,[tint(0xffcb62,0.48),tint(0xffb82f,0)],[0,1])
        c.saveGState()
        c.translateBy(x:p.x,y:p.y)
        for (scale,color) in [(CGFloat(1),0xd28f42),(0.924,0xffdb78),(0.64,0xfff7cd),(0.45,0xffffff)] {
            let l=extent*scale
            c.move(to:CGPoint(x:0,y:l))
            for i in 0..<4 {
                let a=CGFloat(i+1)*pi/2
                let ctrl=CGFloat(0.104)*l
                c.addQuadCurve(to:CGPoint(x:l*sin(a),y:l*cos(a)),
                    control:CGPoint(x:ctrl*(sin(a)-cos(a)),y:ctrl*(sin(a)+cos(a))))
            }
            c.closePath();c.setFillColor(tint(color));c.fillPath()
        }
        c.restoreGState()
    }
    star(1.332,44);star(2.993,31);star(5.233,40)
}
func source(_ name:String) -> CGImage {
    let file=art.appendingPathComponent(name+".png")
    let image=CGImageSourceCreateImageAtIndex(CGImageSourceCreateWithURL(file as CFURL,nil)!,0,nil)!
    precondition(image.width==image.height)
    return image
}
let middle=tile { c in
    c.draw(source("Dawnsword"),in:CGRect(x:145,y:136,width:734,height:734))
}
let front=tile { c in
    c.draw(source("Skywhale"),in:CGRect(x:137,y:116,width:750,height:750))
}
let layers=[("Front",front),("Middle",middle),("Back",back)]
try FileManager.default.createDirectory(at:stage,withIntermediateDirectories:true)
try catalogRecord(catalog)
try catalogRecord(stack,["layers":layers.map{["filename":$0.0+".solidimagestacklayer"]}])
for (name,pic) in layers {
    let layer=stack.appendingPathComponent(name+".solidimagestacklayer"), images=layer.appendingPathComponent("Content.imageset")
    try catalogRecord(layer)
    try catalogRecord(images,["images":[["filename":name+".png","idiom":"vision","scale":"2x"]]])
    save(pic,images.appendingPathComponent(name+".png"))
    save(pic,stage.appendingPathComponent(name+".png"))
}
let crest=catalog.appendingPathComponent("Crest.imageset")
try catalogRecord(crest,["images":[["filename":"Crest.png","idiom":"vision","scale":"2x"]]])
let thumbnail=CGContext(data:nil,width:256,height:256,bitsPerComponent:8,bytesPerRow:1024,space:srgb,bitmapInfo:CGImageAlphaInfo.premultipliedLast.rawValue)!
thumbnail.interpolationQuality = .high
// The small launch-window mark uses both alpha layers. The actual app
// icon always uses the separate, non-flattened three-plane image stack.
for image in [middle,front] {thumbnail.draw(image,in:CGRect(x:-18,y:-18,width:292,height:292))}
save(thumbnail.makeImage()!,crest.appendingPathComponent("Crest.png"))
let preview=tile { c in
    c.addEllipse(in:full.insetBy(dx:1,dy:1));c.clip()
    for (_,picture) in layers.reversed(){c.draw(picture,in:full)}
}
save(preview,stage.appendingPathComponent("SAO-图标预览.png"))
save(tile(true){c in for (_,picture) in layers.reversed(){c.draw(picture,in:full)}},stage.appendingPathComponent("SAO-完整方形.png"))
let sample=tile { c in
    c.setFillColor(tint(0x0b1425));c.fill(full)
    func place(_ width: CGFloat,_ y: CGFloat,_ x: CGFloat=512) {
        c.draw(preview,in:CGRect(x:x-width/2,y:y-width/2,width:width,height:width))
    }
    place(660,610);place(164,159,321);place(96,159);place(48,159,669)
}
save(sample,stage.appendingPathComponent("SAO-尺寸对照.png"))
let planes=tile(true) { c in
    c.setFillColor(tint(0x0b1425));c.fill(full)
    for (n,image) in [back,middle,front,preview].enumerated() {
        let start=CGPoint(x:CGFloat(n%2)*496+42,y:CGFloat(1-n/2)*496+42)
        let r=CGRect(origin:start,size:CGSize(width:444,height:444))
        c.saveGState();c.addEllipse(in:r);c.clip()
        c.setFillColor(tint(0x162643));c.fill(r)
        c.draw(image,in:r)
        c.restoreGState()
    }
}
save(planes,stage.appendingPathComponent("SAO-分层.png"))
print("SAO | layered icon | 1024 x 1024 | 3 layers")
