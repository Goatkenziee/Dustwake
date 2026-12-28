// The chain: tears something loose, throws it, and carries whoever holds it up under the vault.
module.exports={options:'?Bots=0?Gate=0?Muster=0?Guns=0',scenes:[
 {name:'throw',run:async F=>{await F.do("App.M._dw_pick(0)");await F.skip(.5);await F.do("App.M._dw_clear();App.M._dw_safe(900)");await F.place(-5250,-10,96,2,-4);await F.skip(.6);await F.post(-3700,-20,0,180,0);await F.settle();
   await F.act({look:{x:-4460,y:20,z:55},walk:[-4930,-10,0],ease:10});await F.roll(1.1);await F.tap('X');await F.roll(1.1);await F.act({look:'guard',walk:null,ease:12});await F.roll(.6);await F.tap('LeftMouseButton');await F.roll(2);await F.stop();}},
 {name:'hang',run:async F=>{await F.do("App.M._dw_clear()");await F.place(-6300,0,96,0,10);await F.skip(1);await F.post(-5250,0,0,180,0);await F.settle();
   await F.act({look:[0,42],ease:10});await F.roll(.5);await F.down('X');await F.roll(1.3);await F.act({look:'guard',ease:9});await F.roll(.7);await F.act({fire:true});await F.until("!Act.near",5);await F.act({fire:false});await F.roll(.8);await F.up('X');await F.roll(1.2);await F.stop();}},
]};
