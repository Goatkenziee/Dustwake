// Searching a cabinet by the light of the lamp, then the coal hoist: call it, hold out until it is there, ride down, home.
module.exports={options:'?Bots=0?Gate=0?Muster=0?Guns=0',scenes:[
 {name:'search',run:async F=>{await F.do("App.M._dw_pick(0)");await F.skip(.5);await F.do("App.M._dw_clear();App.M._dw_safe(900)");await F.place(-9080,1850,96,180,-6);await F.skip(.6);await F.do("App.M._dw_act(6)");await F.skip(.5);await F.settle();
   await F.act({look:{x:-9215,y:1850,z:150},ease:8});await F.roll(.4);await F.tap('E');await F.roll(3.4);await F.stop();}},
 {name:'hoist',run:async F=>{await F.do("App.M._dw_clear();App.M._dw_clock(800)");await F.place(-3620,3250,96,60,-4);await F.skip(9);await F.settle();
   await F.act({walk:[-3400,3540,0],look:{x:-3350,y:3760,z:150},ease:8});await F.roll(1.1);await F.act({walk:null});await F.tap('E');await F.roll(1.3);await F.act({look:'guard',fire:true,ease:9});await F.roll(5.6);
   await F.act({fire:false,look:{x:-3350,y:3760,z:150}});await F.roll(2.1);await F.stop();await F.roll(6.4);}},
]};
