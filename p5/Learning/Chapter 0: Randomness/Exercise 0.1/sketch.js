let walker;

function setup(){
  createCanvas(windowWidth, windowHeight);
  walker = new Walker();
  background(255);
}

function draw(){
  walker.display();
  walker.walk(1);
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
    let xstep = random(-2.75, 3.25) * steps;
    let ystep = random(-2.75, 3.25) * steps;
    
    this.x += xstep;
    this.y += ystep;
  }
}
