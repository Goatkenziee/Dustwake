// The long corridor: run, slide, green rounds out of the slide. Then the dark one behind the wards: only the lamp, two guards, the heavy gun.
module.exports={options:'?Bots=0?Gate=0?Muster=0?Guns=0',scenes:[
 {name:'throat',run:async F=>{await F.do("App.M._dw_pick(0)");await F.skip(.5);await F.do("App.M._dw_clear();App.M._dw_safe(900)");await F.place(-6560,20,96,0,-3);await F.skip(.8);await F.post(-3750,-40,0,180,0);await F.settle();
   await F.act({walk:[-4300,0,0],run:true,level:-4});await F.roll(1.7);await F.down('C');await F.roll(.15);await F.act({look:'guard',ease:13});await F.up('C');await F.roll(.42);await F.act({fire:true,run:false});await F.roll(.35);await F.act({walk:[-5150,-120,0]});
   await F.until("!Act.near",5);await F.act({fire:false});await F.roll(.45);await F.act({walk:[-4300,40,0],look:{x:-2600,y:20,z:120},ease:4,run:false});await F.tap('R');await F.roll(2.1);await F.stop();}},
 {name:'dark',run:async F=>{await F.do("App.M._dw_clear()");await F.place(-7300,2400,96,0,-3);await F.tap('Two',.03);await F.skip(1.6);await F.do("App.M._dw_act(6)");await F.post(-5500,2370,0,180,0);await F.post(-5150,2450,0,180,1);await F.skip(.4);await F.settle();
   await F.act({walk:[-5300,2400,0],run:false,level:-2,sway:1.6});await F.roll(2.7);await F.act({look:'guard',ease:9});await F.roll(.45);await F.down('RightMouseButton');await F.act({walk:null});await F.roll(.3);await F.act({fire:true});await F.until("!Act.near",6);
   await F.act({fire:false});await F.up('RightMouseButton');await F.roll(1.8);await F.stop();}},
]};
