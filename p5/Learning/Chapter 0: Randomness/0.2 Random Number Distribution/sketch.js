let randomCounts = [];
let total = 20;

function setup(){
    createCanvas(windowWidth, windowHeight);
    for(let i = 0; i < total; i++)
        randomCounts[i] = 0;
}

function draw(){
    background(255);

    let index = floor(random(randomCounts.length));
    randomCounts[index]++;

    let w = width / randomCounts.length;

    for(let i = 0; i < randomCounts.length; i++){
        stroke(0);
        fill(127);
        rect(w*i, height - randomCounts[i], w - 1, randomCounts[i]);

        fill(0, 0, 0);
        textSize(32);
        textFont('Georgia');
        textAlign(CENTER, CENTER);
        text(i, ((w*i) - (w/2)) + w, height - 20);
    }
}