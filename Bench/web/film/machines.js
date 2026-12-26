// A kettledrum that hunts by rolling, and the bell mother between the shelves of the warehouse.
module.exports={options:'?Bots=0?Gate=0?Muster=0?Guns=1',scenes:[
 {name:'kettle',run:async F=>{await F.do("App.M._dw_pick(0)");await F.skip(.5);await F.do("App.M._dw_clear();App.M._dw_safe(900)");await F.place(-6300,0,96,0,-4);await F.tap('BackSpace',.03);await F.skip(1.6);await F.post(-4900,20,0,180,5);await F.settle();
   await F.act({look:'guard',ease:9});await F.roll(1.2);await F.act({fire:true});await F.roll(1.0);await F.act({fire:false});await F.until("Act.near&&Act.near[3]<520",4);await F.down('D');await F.tap('LeftAlt');await F.roll(.5);await F.up('D');await F.roll(.5);await F.act({fire:true,ease:11});await F.until("!Act.near",4.5);await F.act({fire:false});await F.roll(1);await F.stop();}},
 {name:'mother',run:async F=>{await F.do("App.M._dw_clear()");await F.place(3000,0,96,0,3);await F.tap('Hyphen',.03);await F.skip(1.6);await F.post(5600,0,0,180,3);await F.skip(.3);await F.settle();
   await F.act({walk:[3900,60,0],look:'guard',ease:6,sway:1.4});await F.roll(2.2);await F.down('LeftMouseButton');await F.roll(.9);await F.up('LeftMouseButton');await F.act({walk:[3900,-500,0]});await F.roll(1.3);await F.down('LeftMouseButton');await F.roll(.9);await F.up('LeftMouseButton');await F.roll(2);await F.stop();}},
]};
