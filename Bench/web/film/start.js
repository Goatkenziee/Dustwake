// The start page, the crew lining up, the first steps into the bay.
module.exports={options:'?Bots=1?Gate=0?Muster=11?Guns=0',scenes:[
 {name:'title',run:async F=>{await F.skip(.1);await F.settle();await F.roll(3.6);}},
 {name:'line-up',run:async F=>{await F.do("App.M._dw_pick(0)");await F.roll(5.4);await F.tap('E');await F.roll(.6);
   for(let i=0;i<30&&await F.get("(App.S=state(),App.S.eye[21])===1");i++)await F.skip(.5);}},
 {name:'first steps',run:async F=>{await F.act({walk:[-8700,0,0],run:false,level:-2});await F.roll(1.2);await F.act({run:true});await F.roll(2.6);await F.stop();}},
]};
