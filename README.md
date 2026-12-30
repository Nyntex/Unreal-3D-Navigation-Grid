# 3D Navigation Grid for Unreal Engine

A relatively simply 3d navigation grid that allows for pathfinding of flying units in Unreal Engine 5.
It supports static colliders, using bounding boxes for simplicity reasons, and updating of dynamic colliders, although no dynamic colliders are present in the example of this project.



## Grid

The Grid is a spatial octree with an integrated pathfinder running fully asynchronously on it's own thread.
All operations made with the octree are threadsafe and it utilzes temporary values for the game thread to access so that applying changes to the octree
brings no stutter to the game thread. However, this is not always possible: Pathfind requests for example still have to wait for the calculation lock, and the bigger the octree the longer the waiting. This is still no problem for the game thread, since the pathfinding is running on another seperate thread, however for the units it might take a while before they receive their path and are allowed to move.

The generated Octree with static colliders in the world:</br>
<img src="https://github.com/user-attachments/assets/68e8c17a-121a-49c6-831b-921a53ccb020" width="400">


Pathfinding in action:</br>
<img src="https://github.com/user-attachments/assets/57d18617-b4a6-440d-a672-0b44bedda2bc" width="400">


## Latent Action

With this grid we can use a new node, the "Move to Actor or Location 3D"-Node which handles the movement of the APawn calling it. However, this only works if the APawn uses [Unreal Engine's Character Movement Component](https://dev.epicgames.com/documentation/en-us/unreal-engine/networking-and-multiplayer-in-unreal-engine?application_version=5.4), because I use the movement input. I know not everybody would use this component and I'm certain there are better ways but most of them will include creating either a new movement component or having a huge amount more code. So, again, I made this for simplicity reasons. 
This node can only be called once per APawn, canceling any other node of this type resulting in the cancel node being called. Also, if you use this node make sure there are no other Movement Nodes running as they interfere with each other.  

![image](https://github.com/user-attachments/assets/3a078c3e-bfd2-45e8-aacb-341707d4cef0)

It can be used to make constant movement, like this:  
![image](https://github.com/user-attachments/assets/c74777cd-8b03-4ae9-a045-592cf1c64c90)

## End Note

This project is not yet finished, there are still some edges I want to smooth out. I want to add an async gameplay action next to the latent action and want to make sure that there are more inputs and outputs to have anything that one might need available.

---

This project was made using the [Unreal Engine 5.4](https://www.unrealengine.com/en-US/) by Epic Games
