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
    let r = random(1);

    if(r < 0.4)
      this.x += steps;
    else if(r < 0.6)
      this.x -= steps;
    else if(r < 0.8)
      this.y += steps;
    else
      this.y -= steps;
  }
}
