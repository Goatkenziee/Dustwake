// Runs inside the page: the hand on the mouse, the feet, the trigger. Everything goes through the same keys and the same mouse a player has.
window.Act={
  look:null,        // where the eyes want to go: [yaw,pitch] in degrees, or a point {x,y,z}, or 'guard'
  walk:null,        // a point on the floor to walk to, or null
  run:false,fire:false,ease:9,lead:0,drop:0,
  v:[0,0],held:{},shot:0,err:180,near:null,arrived:false,t:0,sway:1,
  key(k,d){if(!!this.held[k]===!!d)return;this.held[k]=d;App.key(k,d);},
  eye(){const p=App.M._dw_floats(4)>>2;return App.M.HEAPF32.subarray(p,p+24);},
  guard(){const p=App.M._dw_near()>>2,h=App.M.HEAPF32.subarray(p,p+12);return h[3]<0?null:Array.from(h);},
  // one step of 1/60 second, before the game's own
  step(){
    const dt=1/60,E=this.S||(this.S=[0,0,0,1,0,0]);App.M._dw_draw();const e=this.eye();for(let i=0;i<6;i++)E[i]=e[i];this.t+=dt;
    let yaw=Math.atan2(E[4],E[3])*57.29578,pitch=Math.asin(Math.max(-1,Math.min(1,E[5])))*57.29578,ty=yaw,tp=pitch,go=null;const g=this.near=this.guard();
    if(this.walk){const near=Math.hypot(this.walk[0]-E[0],this.walk[1]-E[1])<75,s=near?-1000:App.M._dw_steer(this.walk[0],this.walk[1],this.walk[2]);this.arrived=s<-900;if(!this.arrived)go=s;}   // close to the goal the way there swings about: that is the end of it
    let to=this.look;if(to==='guard')to=g?{x:g[0],y:g[1],z:g[2]}:null;
    if(to&&to.x!==undefined){const x=to.x-E[0],y=to.y-E[1],z=to.z-E[2];ty=Math.atan2(y,x)*57.29578;tp=Math.atan2(z,Math.hypot(x,y))*57.29578+this.drop;}
    else if(to){ty=to[0];tp=to[1];}else if(go!==null){this.way=[ty=go,tp=this.level??-3];}else if(this.way)[ty,tp]=this.way;
    // a hand is a spring with weight, and it is never quite still
    const n=this.sway,wy=n*(.32*Math.sin(this.t*1.9)+.2*Math.sin(this.t*3.7+1)),wp=n*(.24*Math.sin(this.t*1.4+2)+.14*Math.sin(this.t*4.3));ty+=wy;tp+=wp;
    const dy=((ty-yaw)%360+540)%360-180,dp=tp-pitch,w=this.ease;this.err=Math.hypot(dy,dp);
    this.v[0]+=(w*w*dy-1.8*w*this.v[0])*dt;this.v[1]+=(w*w*dp-1.8*w*this.v[1])*dt;const cap=420;this.v[0]=Math.max(-cap,Math.min(cap,this.v[0]));this.v[1]=Math.max(-cap,Math.min(cap,this.v[1]));
    App.M._dw_look(this.v[0]*dt,this.v[1]*dt);
    // the feet: which of W A S D goes that way, seen from where one looks
    if(go!==null){const d=((go-yaw)%360+540)%360-180,a=Math.abs(d);this.key('W',a<68);this.key('S',a>112);this.key('D',d>22&&d<158);this.key('A',d<-22&&d>-158);this.key('LeftShift',this.run&&a<40);}
    else for(const k of ['W','A','S','D','LeftShift'])if(!this.own)this.key(k,false);
    const hit=this.fire&&(this.fire==='free'||(g&&this.err<Math.max(.5,Math.atan2(26,g[3])*57.29578)));this.key('LeftMouseButton',!!hit);
  },
  stop(){this.walk=this.way=null;this.fire=false;this.look=null;for(const k in this.held)this.key(k,false);}
};
