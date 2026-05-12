/**
 * @file highscore.c
 * @brief Implementation of the highscore system.
 * @author Mariem Benmrad
 * @version 0.1
 * @date May 2026
 */
#include "highscore.h"
#include <stdio.h>
#include <string.h>

/**
 * @brief Loads all history from file and sorts the top 3 into the struct.
 */
void load_scores(Highscore *h) {
    char all_names[500][50];
    int all_scores[500];
    int count = 0;
    int i, j, tempS;
    char tempN[50];

    FILE *f = fopen("scores.txt", "r");
    if (f) {
        while (fscanf(f, "%49s %d", all_names[count], &all_scores[count]) == 2) {
            count++;
            if (count >= 500) break;
        }
        fclose(f);
    }

    // Parallel array sorting (Descending)
    for (i = 0; i < count - 1; i++) {
        for (j = 0; j < count - i - 1; j++) {
            if (all_scores[j] < all_scores[j + 1]) {
                tempS = all_scores[j];
                all_scores[j] = all_scores[j + 1];
                all_scores[j + 1] = tempS;

                strcpy(tempN, all_names[j]);
                strcpy(all_names[j], all_names[j + 1]);
                strcpy(all_names[j + 1], tempN);
            }
        }
    }

    // Push only top 3 to the struct for display
    for (i = 0; i < 3; i++) {
        if (i < count) {
            h->scores[i] = all_scores[i];
            strncpy(h->names[i], all_names[i], 49);
        } else {
            h->scores[i] = 0;
            h->names[i][0] = '\0';
        }
    }
}

void init_highscore(Highscore *h, SDL_Renderer *renderer, int playerScore)
{
    SDL_Surface *surface;
    memset(h, 0, sizeof(Highscore));

    h->playerScore = playerScore;
    h->interface = 0;
    h->playerName[0] = '\0';

    // Image loading
    surface = IMG_Load("img/png/background-01.png");
    if (surface) { h->background_entry = SDL_CreateTextureFromSurface(renderer, surface); SDL_FreeSurface(surface); }
    surface = IMG_Load("img/png/background-01.png");
    if (surface) { h->background_scores = SDL_CreateTextureFromSurface(renderer, surface); SDL_FreeSurface(surface); }
    surface = IMG_Load("img/png/star-01-01.png");
    if (surface) { h->star = SDL_CreateTextureFromSurface(renderer, surface); SDL_FreeSurface(surface); }

    // Input box
    surface = IMG_Load("img/png/input-01.png");
    if (surface) {
        h->input.texture = SDL_CreateTextureFromSurface(renderer, surface);
        SDL_QueryTexture(h->input.texture, NULL, NULL, &h->input.pos.w, &h->input.pos.h);
        SDL_FreeSurface(surface);
    } else { h->input.pos.w = 400; h->input.pos.h = 60; }
    h->input.pos.x = (1280 - h->input.pos.w) / 2; h->input.pos.y = 250;

    // Validate button
    surface = IMG_Load("img/png/validate-01.png");
    if (surface) {
        h->validate.texture = SDL_CreateTextureFromSurface(renderer, surface);
        SDL_QueryTexture(h->validate.texture, NULL, NULL, &h->validate.pos.w, &h->validate.pos.h);
        SDL_FreeSurface(surface);
    } else { h->validate.pos.w = 200; h->validate.pos.h = 60; }
    h->validate.pos.x = (1280 - h->validate.pos.w) / 2; h->validate.pos.y = h->input.pos.y + 100;

    // Back & Quit
    surface = IMG_Load("img/png/return-01.png");
    if (surface) {
        h->back.texture = SDL_CreateTextureFromSurface(renderer, surface);
        SDL_QueryTexture(h->back.texture, NULL, NULL, &h->back.pos.w, &h->back.pos.h);
        SDL_FreeSurface(surface);
    }
    h->back.pos.x = 200; h->back.pos.y = 500;

    surface = IMG_Load("img/png/exit-01.png");
    if (surface) {
        h->quit.texture = SDL_CreateTextureFromSurface(renderer, surface);
        SDL_QueryTexture(h->quit.texture, NULL, NULL, &h->quit.pos.w, &h->quit.pos.h);
        SDL_FreeSurface(surface);
    }
    h->quit.pos.x = 850; h->quit.pos.y = 500;

    h->font = TTF_OpenFont("fonts/arial.ttf", 28);
    h->fontTitle = TTF_OpenFont("fonts/arial.ttf", 52);
    h->textColor = (SDL_Color){255, 215, 0, 255};

    h->hoverSound = Mix_LoadWAV("sounds/hover.wav");
    h->victorySound = Mix_LoadWAV("sounds/victory.wav");
    h->victoryMusic = Mix_LoadMUS("sounds/victory_music.wav");

    load_scores(h);
    SDL_StartTextInput();
}

void validate_entry(Highscore *h)
{
    if (strlen(h->playerName) == 0) strcpy(h->playerName, "Player");

    // FIX: Use "a" to append every score to the file
    FILE *f = fopen("scores.txt", "a");
    if (f) {
        fprintf(f, "%s %d\n", h->playerName, h->playerScore);
        fclose(f);
    }

    load_scores(h); // Refresh top 3 display from the updated file

    h->interface = 1;
    Mix_HaltMusic();
    if (h->victoryMusic) Mix_PlayMusic(h->victoryMusic, -1);
    if (h->victorySound) Mix_PlayChannel(-1, h->victorySound, 0);
}

void render_highscore(Highscore *h, SDL_Renderer *renderer)
{
    char scoreStr[64], line[120], rank[4];
    SDL_Surface *surf;
    SDL_Texture *tex;
    SDL_Rect r, dest, starPos;
    int i, y_offset;

    if (h->interface == 0) {
        if (h->background_entry) SDL_RenderCopy(renderer, h->background_entry, NULL, NULL);
        if (h->font) {
            sprintf(scoreStr, "Your score: %d", h->playerScore);
            surf = TTF_RenderText_Blended(h->font, scoreStr, h->textColor);
            if (surf) {
                tex = SDL_CreateTextureFromSurface(renderer, surf);
                r = (SDL_Rect){(1280 - surf->w) / 2, h->input.pos.y - 100, surf->w, surf->h};
                SDL_RenderCopy(renderer, tex, NULL, &r);
                SDL_FreeSurface(surf); SDL_DestroyTexture(tex);
            }
        }
        SDL_RenderCopy(renderer, h->input.texture, NULL, &h->input.pos);
        if (strlen(h->playerName) > 0) {
            surf = TTF_RenderText_Blended(h->font, h->playerName, h->textColor);
            if (surf) {
                tex = SDL_CreateTextureFromSurface(renderer, surf);
                r = (SDL_Rect){h->input.pos.x + 20, h->input.pos.y + (h->input.pos.h - surf->h) / 2, surf->w, surf->h};
                SDL_RenderCopy(renderer, tex, NULL, &r);
                SDL_FreeSurface(surf); SDL_DestroyTexture(tex);
            }
        }
        dest = h->validate.pos;
        if (h->validate.hovered) { dest.w *= 1.1; dest.h *= 1.1; dest.x -= (dest.w - h->validate.pos.w) / 2; dest.y -= (dest.h - h->validate.pos.h) / 2; }
        SDL_RenderCopy(renderer, h->validate.texture, NULL, &dest);
    } else {
        if (h->background_scores) SDL_RenderCopy(renderer, h->background_scores, NULL, NULL);
        if (h->fontTitle) {
            surf = TTF_RenderText_Blended(h->fontTitle, "HIGH SCORES", h->textColor);
            if (surf) {
                tex = SDL_CreateTextureFromSurface(renderer, surf);
                r = (SDL_Rect){(1280 - surf->w) / 2, 30, surf->w, surf->h};
                SDL_RenderCopy(renderer, tex, NULL, &r);
                SDL_FreeSurface(surf); SDL_DestroyTexture(tex);
            }
        }
        y_offset = 160;
        for (i = 0; i < 3; i++) {
            sprintf(rank, "%d.", i + 1);
            surf = TTF_RenderText_Blended(h->font, rank, h->textColor);
            if (surf) {
                tex = SDL_CreateTextureFromSurface(renderer, surf);
                r = (SDL_Rect){340, y_offset, surf->w, surf->h};
                SDL_RenderCopy(renderer, tex, NULL, &r);
                SDL_FreeSurface(surf); SDL_DestroyTexture(tex);
            }
            starPos = (SDL_Rect){380, y_offset, 32, 32};
            if (h->star) SDL_RenderCopy(renderer, h->star, NULL, &starPos);
            if (strlen(h->names[i]) > 0) sprintf(line, "%s  -  %d", h->names[i], h->scores[i]);
            else strcpy(line, "---");
            surf = TTF_RenderText_Blended(h->font, line, h->textColor);
            if (surf) {
                tex = SDL_CreateTextureFromSurface(renderer, surf);
                r = (SDL_Rect){430, y_offset, surf->w, surf->h};
                SDL_RenderCopy(renderer, tex, NULL, &r);
                SDL_FreeSurface(surf); SDL_DestroyTexture(tex);
            }
            y_offset += 70;
        }
        dest = h->back.pos;
        if (h->back.hovered) { dest.w *= 1.1; dest.h *= 1.1; dest.x -= (dest.w-h->back.pos.w)/2; dest.y -= (dest.h-h->back.pos.h)/2; }
        SDL_RenderCopy(renderer, h->back.texture, NULL, &dest);
        dest = h->quit.pos;
        if (h->quit.hovered) { dest.w *= 1.1; dest.h *= 1.1; dest.x -= (dest.w-h->quit.pos.w)/2; dest.y -= (dest.h-h->quit.pos.h)/2; }
        SDL_RenderCopy(renderer, h->quit.texture, NULL, &dest);
    }
}

void handle_highscore_event(Highscore *h, SDL_Event event, int *running)
{
    SDL_Point p;
    int was;
    if (event.type == SDL_QUIT) { *running = 0; return; }
    if (event.type == SDL_MOUSEMOTION) {
        p = (SDL_Point){event.motion.x, event.motion.y};
        if (h->interface == 0) {
            was = h->validate.hovered; h->validate.hovered = SDL_PointInRect(&p, &h->validate.pos);
            if (h->validate.hovered && !was) Mix_PlayChannel(-1, h->hoverSound, 0);
        } else {
            was = h->back.hovered; h->back.hovered = SDL_PointInRect(&p, &h->back.pos);
            if (h->back.hovered && !was) Mix_PlayChannel(-1, h->hoverSound, 0);
            was = h->quit.hovered; h->quit.hovered = SDL_PointInRect(&p, &h->quit.pos);
            if (h->quit.hovered && !was) Mix_PlayChannel(-1, h->hoverSound, 0);
        }
    }
    if (event.type == SDL_MOUSEBUTTONDOWN) {
        p = (SDL_Point){event.button.x, event.button.y};
        if (h->interface == 0 && SDL_PointInRect(&p, &h->validate.pos)) validate_entry(h);
        else if (h->interface == 1) {
            if (SDL_PointInRect(&p, &h->back.pos)) h->go_to_menu = 1;
            if (SDL_PointInRect(&p, &h->quit.pos)) *running = 0;
        }
    }
    if (event.type == SDL_KEYDOWN && h->interface == 0) {
        if (event.key.keysym.sym == SDLK_BACKSPACE && strlen(h->playerName) > 0)
            h->playerName[strlen(h->playerName) - 1] = '\0';
        if (event.key.keysym.sym == SDLK_RETURN) validate_entry(h);
    }
    if (event.type == SDL_TEXTINPUT && h->interface == 0 && strlen(h->playerName) < 49)
        strcat(h->playerName, event.text.text);
}

void free_highscore(Highscore *h) {
    SDL_DestroyTexture(h->background_entry); SDL_DestroyTexture(h->background_scores);
    SDL_DestroyTexture(h->star); SDL_DestroyTexture(h->validate.texture);
    SDL_DestroyTexture(h->input.texture); SDL_DestroyTexture(h->back.texture);
    SDL_DestroyTexture(h->quit.texture);
    TTF_CloseFont(h->font); TTF_CloseFont(h->fontTitle);
    Mix_FreeChunk(h->hoverSound); Mix_FreeChunk(h->victorySound);
    Mix_FreeMusic(h->victoryMusic); SDL_StopTextInput();
}
