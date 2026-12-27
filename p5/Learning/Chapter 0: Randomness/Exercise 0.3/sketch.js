let walker;

function setup(){
  createCanvas(windowWidth, windowHeight);
  walker = new Walker();
  background(255);
}

function draw(){
  walker.display();
  walker.walk(3);
}



class Walker {
  constructor(){
    this.x = width/2;
    this.y = height/2;
  }

  display(){
    stroke(0);
    strokeWeight(5);
    point(this.x, this.y);
  }

  walk(steps){
    let followMouse = random(1);

    if(followMouse < 0.5){

      if(random(1) < 0.5)
        this.x += mouseX > this.x ? steps : -steps;
      else
        this.y += mouseY > this.y ? steps : -steps;
    
    }else{
      let r = random(1);
      if(r < 0.25)
        this.x += steps;
      else if(r < 0.5)
        this.x -= steps;
      else if(r < 0.75)
        this.y += steps;
      else
        this.y -= steps;
    }
  }
}
