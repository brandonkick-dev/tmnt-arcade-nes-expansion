#ifndef TMNT_SHOGUN_SPRITE_H
#define TMNT_SHOGUN_SPRITE_H

typedef enum { SHOGUN_POSE_IDLE, SHOGUN_POSE_WALK_A, SHOGUN_POSE_WALK_B, SHOGUN_POSE_CHARGE,
               SHOGUN_POSE_SLASH, SHOGUN_POSE_HURT, SHOGUN_POSE_DOWN, SHOGUN_POSE_COUNT } shogun_pose_id;

#define SHOGUN_FIRST_CELL  0x3400      /* pose p uses cells SHOGUN_FIRST_CELL + p * 16 */
#define SHOGUN_SPRITE_BANK 8           /* measured (Task 3.12): the Dojo play uses sprite banks 0-3, 7 and 15; 8 is free */

#endif /* TMNT_SHOGUN_SPRITE_H */
