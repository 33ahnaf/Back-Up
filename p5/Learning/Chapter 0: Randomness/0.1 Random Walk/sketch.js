let walker;

function setup(){
  createCanvas(windowWidth, windowHeight);
  walker = new Walker();
  background(255);
}

function draw(){
  walker.display();
  walker.walk(5);
}



class Walker {
  constructor(){
    this.x = width/2;
    this.y = height/2;
  }

  display(){
    stroke(0);
    strokeWeight(9);
    point(this.x, this.y);
  }

  walk(steps){
    let xstep = (floor(random(3)) - 1) * steps;
    let ystep = (floor(random(3)) - 1) * steps;
    
    this.x += xstep;
    this.y += ystep;
  }
}
