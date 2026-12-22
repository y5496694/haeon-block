// The exported toy primitives occupy eight consecutive mesh slots.
// Keep the native simulation and its complete collision geometry intact.
function simpleMeshes(gl){
    const result=[];
    function upload(vertices,indices){
        const v=gl.createBuffer(),i=gl.createBuffer();
        gl.bindVertexArray(null);
        gl.bindBuffer(gl.ARRAY_BUFFER,v);
        gl.bufferData(gl.ARRAY_BUFFER,new Float32Array(vertices),gl.STATIC_DRAW);
        gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER,i);
        gl.bufferData(gl.ELEMENT_ARRAY_BUFFER,new Uint32Array(indices),gl.STATIC_DRAW);
        return {v,i,n:indices.length};
    }
    const tau=Math.PI*2;
    for(const kind of [1,2,3]){
        const sides=kind===3?12:8,rows=kind===1?1:kind===2?4:5;
        const vs=[],ids=[];
        for(let j=0;j<=rows;j++)for(let i=0;i<=sides;i++){
            const u=i/sides,v=j/rows,a=u*tau,x=Math.cos(a),z=Math.sin(a);
            const b=kind===2?(v-.5)*Math.PI:kind===3?v*tau:0;
            const r=Math.cos(b),h=Math.sin(b),rad=kind===3?.47+.03*r:.5*r;
            vs.push(x*rad,kind===1?v-.5:kind===2?h*.5:h*.03,z*rad,x*r,h,z*r,u,v);
            if(i&&j){
                const k=j*(sides+1)+i;
                ids.push(k-sides-2,k-1,k,k-sides-2,k,k-sides-1);
            }
        }
        if(kind===1)for(const sign of [-1,1]){
            const center=vs.length/8;
            vs.push(0,sign*.5,0,0,sign,0,.5,.5);
            for(let k=0;k<=sides;k++){
                const x=.5*Math.cos(k*tau/sides),z=.5*Math.sin(k*tau/sides);
                vs.push(x,sign*.5,z,0,sign,0,x+.5,z+.5);
                if(k)ids.push(center,center+k,center+k+1);
            }
        }
        result[kind]=upload(vs,ids);
    }
    return result;
}
